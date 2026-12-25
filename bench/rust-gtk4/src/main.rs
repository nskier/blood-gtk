use std::cell::{Cell, RefCell};
use std::fmt::Write as _;
use std::hint::black_box;
use std::io::{self, Write};
use std::rc::Rc;
use std::time::{Duration, Instant};

use gtk4::glib;
use gtk4::prelude::*;
use gtk4::{gio, pango};
use libadwaita as adw;
use libadwaita::prelude::*;
use memchr::{memchr, memchr_iter, memmem};

#[inline(never)]
fn opaque_str(s: &str) -> &str {
    black_box(s)
}

// ============================================================================
// Shared deterministic 100,000-row synthetic log corpus
// ============================================================================
const CORPUS_ROWS: u64 = 100_000;

#[inline(always)]
fn synthetic_level(i: u64) -> &'static [u8] {
    match i % 20 {
        0 => b"ERR",
        3 | 11 => b"WARN",
        7 | 15 => b"PERF",
        _ => b"INFO",
    }
}

const SUBS: [&[u8]; 6] = [
    b"blood.reconciler",
    b"gtk.gsk.vulkan",
    b"adw.breakpoint",
    b"blood.gir",
    b"glib.mainctx",
    b"blood.vlist",
];

const MSGS: [&[u8]; 5] = [
    b"Committed SoA slab diff with 0 heap allocations",
    b"Presented Adwaita frame via GSK Vulkan pipeline",
    b"Skipped memoized subtree in O(1) on unchanged rev",
    b"Recycled visible GtkListItem row from flat arena",
    b"Drained batched GLib event ring without re-entrancy",
];

#[inline(always)]
fn push_u64(out: &mut Vec<u8>, mut v: u64) {
    let mut tmp = [0u8; 24];
    let mut pos = 24;
    loop {
        pos -= 1;
        tmp[pos] = b'0' + (v % 10) as u8;
        v /= 10;
        if v == 0 {
            break;
        }
    }
    out.extend_from_slice(&tmp[pos..]);
}

fn filter_corpus(query: &str, out: &mut Vec<u8>) -> u64 {
    let query = black_box(query).as_bytes();
    out.clear();
    let finder = if query.is_empty() {
        None
    } else {
        Some(memmem::Finder::new(query))
    };
    let mut matched = 0u64;

    const SEP1: &[u8] = b"\t#";
    const SEP2: &[u8] = b"  [";
    const SEP3: &[u8] = b"]  ";
    const SEP4: &[u8] = b"\tframe_latency=";
    const SEP5: &[u8] = "\u{00b5}s  \u{00b7}  zero-unsafe SoA row\n".as_bytes();

    for i in 0..CORPUS_ROWS {
        let lvl = synthetic_level(i);
        let sub = SUBS[(i % 6) as usize];
        let msg = MSGS[(i % 5) as usize];

        let q_ok = match &finder {
            None => true,
            Some(f) => f.find(sub).is_some() || f.find(msg).is_some() || f.find(lvl).is_some(),
        };

        if q_ok {
            matched += 1;
            let us = 12 + ((i * 37) % 480);
            out.reserve(lvl.len() + sub.len() + msg.len() + 96);
            out.extend_from_slice(lvl);
            out.extend_from_slice(SEP1);
            push_u64(out, i);
            out.extend_from_slice(SEP2);
            out.extend_from_slice(sub);
            out.extend_from_slice(SEP3);
            out.extend_from_slice(msg);
            out.extend_from_slice(SEP4);
            push_u64(out, us);
            out.extend_from_slice(SEP5);
        }
    }
    matched
}

// ============================================================================
// Virtualized GtkListView (zero GObject-per-row flat arena + recycled items)
// ============================================================================
struct VListState {
    string_list: gtk4::StringList,
    row_count: u32,
    offsets: Vec<u32>,
    lengths: Vec<u32>,
    arena: Vec<u8>,
}

struct VList {
    widget: gtk4::ListView,
    state: Rc<RefCell<VListState>>,
}

impl VList {
    fn new() -> Self {
        let string_list = gtk4::StringList::new(&[]);
        let sel = gtk4::SingleSelection::new(Some(string_list.clone()));
        let fac = gtk4::SignalListItemFactory::new();

        let state = Rc::new(RefCell::new(VListState {
            string_list,
            row_count: 0,
            offsets: Vec::new(),
            lengths: Vec::new(),
            arena: Vec::new(),
        }));

        fac.connect_setup(|_, obj| {
            let item = obj.downcast_ref::<gtk4::ListItem>().unwrap();
            let row = gtk4::Box::new(gtk4::Orientation::Horizontal, 12);
            row.set_margin_top(6);
            row.set_margin_bottom(6);
            row.set_margin_start(12);
            row.set_margin_end(12);

            let badge = gtk4::Label::new(Some(""));
            badge.set_valign(gtk4::Align::Center);
            row.append(&badge);

            let text_col = gtk4::Box::new(gtk4::Orientation::Vertical, 2);
            text_col.set_hexpand(true);

            let title = gtk4::Label::new(Some(""));
            title.set_xalign(0.0);
            title.set_ellipsize(pango::EllipsizeMode::End);
            title.add_css_class("heading");

            let sub = gtk4::Label::new(Some(""));
            sub.set_xalign(0.0);
            sub.set_ellipsize(pango::EllipsizeMode::End);
            sub.add_css_class("dim-label");
            sub.add_css_class("caption");

            text_col.append(&title);
            text_col.append(&sub);
            row.append(&text_col);

            item.set_child(Some(&row));
        });

        let st_bind = Rc::clone(&state);
        fac.connect_bind(move |_, obj| {
            let item = obj.downcast_ref::<gtk4::ListItem>().unwrap();
            let Some(row) = item.child() else { return };
            let pos = item.position() as usize;
            let st = st_bind.borrow();
            if pos >= st.row_count as usize {
                return;
            }

            let start = st.offsets[pos] as usize;
            let total = st.lengths[pos] as usize;
            let slice = &st.arena[start..start + total];
            let clamped = &slice[..slice.len().min(511)];

            let (s_badge, s_title, s_sub) = if let Some(p1) = memchr(b'\t', clamped) {
                let badge = &clamped[..p1];
                let rest = &clamped[p1 + 1..];
                if let Some(p2) = memchr(b'\t', rest) {
                    (badge, &rest[..p2], &rest[p2 + 1..])
                } else {
                    (badge, rest, &[][..])
                }
            } else {
                (&[][..], clamped, &[][..])
            };

            if let Some(badge_w) = row.first_child() {
                if let Some(badge_lbl) = badge_w.downcast_ref::<gtk4::Label>() {
                    if let Ok(s) = std::str::from_utf8(s_badge) {
                        badge_lbl.set_text(s);
                    }
                }
                if let Some(text_col) = badge_w.next_sibling() {
                    if let Some(title_w) = text_col.first_child() {
                        if let Some(title_lbl) = title_w.downcast_ref::<gtk4::Label>() {
                            if let Ok(s) = std::str::from_utf8(s_title) {
                                title_lbl.set_text(s);
                            }
                        }
                        if let Some(sub_w) = title_w.next_sibling() {
                            if let Some(sub_lbl) = sub_w.downcast_ref::<gtk4::Label>() {
                                if let Ok(s) = std::str::from_utf8(s_sub) {
                                    sub_lbl.set_text(s);
                                }
                            }
                        }
                    }
                }
            }
        });

        let lv = gtk4::ListView::new(Some(sel), Some(fac));
        lv.set_single_click_activate(true);
        lv.set_hexpand(true);
        lv.set_vexpand(true);

        Self { widget: lv, state }
    }

    fn set_rows(&self, bytes: &[u8]) {
        let (sl, old_count, count) = {
            let mut st = self.state.borrow_mut();
            let old_count = st.row_count;
            st.offsets.clear();
            st.lengths.clear();
            st.arena.clear();

            if !bytes.is_empty() {
                st.arena.extend_from_slice(bytes);
                let mut start = 0usize;
                for pos in memchr_iter(b'\n', bytes) {
                    st.offsets.push(start as u32);
                    st.lengths.push((pos - start) as u32);
                    start = pos + 1;
                }
                if start < bytes.len() {
                    st.offsets.push(start as u32);
                    st.lengths.push((bytes.len() - start) as u32);
                }
            }

            let count = st.offsets.len() as u32;
            st.row_count = count;
            (st.string_list.clone(), old_count, count)
        };

        let empty_ptrs: Vec<&str> = vec![""; count as usize];
        sl.splice(0, old_count, &empty_ptrs);
    }
}

// ============================================================================
// Frame tick wait helper
// ============================================================================
fn drain_main_context() {
    let ctx = glib::MainContext::default();
    while ctx.pending() {
        ctx.iteration(false);
    }
}

fn wait_for_frames(win: &adw::ApplicationWindow, target_frames: i32) -> i32 {
    let ticks = Rc::new(Cell::new(0i32));
    let ticks_cb = Rc::clone(&ticks);
    let id = win.add_tick_callback(move |_, _| {
        ticks_cb.set(ticks_cb.get() + 1);
        glib::ControlFlow::Continue
    });
    win.present();

    let ctx = glib::MainContext::default();
    let deadline = Instant::now() + Duration::from_secs(5);
    while Instant::now() < deadline {
        while ctx.pending() {
            ctx.iteration(false);
        }
        if win.is_mapped() && win.width() > 0 && ticks.get() >= target_frames {
            break;
        }
        ctx.iteration(true);
    }
    id.remove();
    ticks.get()
}

// ============================================================================
// Common 50-label window builder
// ============================================================================
struct BenchWin {
    _app: adw::Application,
    _hold: gio::ApplicationHoldGuard,
    win: adw::ApplicationWindow,
    labels: Vec<gtk4::Label>,
    vlist: Option<VList>,
}

fn create_bench_window(include_vlist: bool) -> BenchWin {
    adw::init().expect("adw::init failed");
    let app = adw::Application::new(Some("org.bench.rust_gtk4"), gio::ApplicationFlags::NON_UNIQUE);
    app.register(gio::Cancellable::NONE)
        .expect("app.register failed");
    let hold = app.hold();

    let win = adw::ApplicationWindow::new(&app);
    win.set_title(Some("Benchmark Rust gtk4-rs"));
    win.set_default_size(800, 600);
    win.set_resizable(false);
    win.set_size_request(800, 600);

    let tv = adw::ToolbarView::new();
    let hb = adw::HeaderBar::new();
    let wt = adw::WindowTitle::new("Benchmark Rust gtk4-rs", "GTK4 + Libadwaita");
    hb.set_title_widget(Some(&wt));
    tv.add_top_bar(&hb);

    let scrolled = gtk4::ScrolledWindow::new();
    scrolled.set_policy(gtk4::PolicyType::Automatic, gtk4::PolicyType::Automatic);
    scrolled.set_hexpand(true);
    scrolled.set_vexpand(!include_vlist);
    if include_vlist {
        scrolled.set_size_request(-1, 180);
    }

    let vbox = gtk4::Box::new(gtk4::Orientation::Vertical, 4);
    let mut labels = Vec::with_capacity(50);
    let mut buf = String::with_capacity(16);
    for i in 0..50 {
        buf.clear();
        let _ = write!(&mut buf, "Row {}", i);
        let lbl = gtk4::Label::new(Some(&buf));
        lbl.set_xalign(0.0);
        vbox.append(&lbl);
        labels.push(lbl);
    }
    scrolled.set_child(Some(&vbox));

    let vlist = if include_vlist {
        let outer = gtk4::Box::new(gtk4::Orientation::Vertical, 0);
        outer.append(&scrolled);
        let vl_scroll = gtk4::ScrolledWindow::new();
        vl_scroll.set_policy(gtk4::PolicyType::Automatic, gtk4::PolicyType::Automatic);
        vl_scroll.set_hexpand(true);
        vl_scroll.set_vexpand(true);
        let vl = VList::new();
        vl_scroll.set_child(Some(&vl.widget));
        outer.append(&vl_scroll);
        tv.set_content(Some(&outer));
        Some(vl)
    } else {
        tv.set_content(Some(&scrolled));
        None
    };

    win.set_content(Some(&tv));
    BenchWin {
        _app: app,
        _hold: hold,
        win,
        labels,
        vlist,
    }
}

fn destroy_bench_window(bw: BenchWin) {
    bw.win.close();
    drain_main_context();
    drop(bw);
}

fn main() {
    let t_entry = Instant::now();
    let mut mode = String::from("startup");
    let mut args = std::env::args().skip(1);
    while let Some(arg) = args.next() {
        if arg == "--mode" {
            if let Some(m) = args.next() {
                mode = m;
            }
        }
    }

    match mode.as_str() {
        "startup" => {
            let bw = create_bench_window(false);
            let frames = wait_for_frames(&bw.win, 1);
            let elapsed_ms = t_entry.elapsed().as_secs_f64() * 1e3;
            let w = bw.win.width();
            let h = bw.win.height();
            println!(
                "BENCH_JSON:{{\"impl\":\"rust-gtk4\",\"mode\":\"startup\",\"elapsed_ms\":{:.3},\"width\":{},\"height\":{},\"frames\":{}}}",
                elapsed_ms, w, h, frames
            );
            let _ = io::stdout().flush();
            destroy_bench_window(bw);
        }

        "rss-hold" | "rss-base" => {
            let is_hold = mode == "rss-hold";
            let bw = create_bench_window(is_hold);
            let matched = if is_hold {
                let mut buf = Vec::new();
                let m = filter_corpus(opaque_str(""), &mut buf);
                bw.vlist.as_ref().unwrap().set_rows(&buf);
                drop(buf);
                m
            } else {
                0
            };

            let frames = wait_for_frames(&bw.win, 5);
            let pid = std::process::id();
            println!("PID:{} READY", pid);
            let _ = io::stdout().flush();

            let hold_end = Instant::now() + Duration::from_millis(1500);
            while Instant::now() < hold_end {
                drain_main_context();
                std::thread::sleep(Duration::from_millis(20));
            }
            println!(
                "BENCH_JSON:{{\"impl\":\"rust-gtk4\",\"mode\":\"{}\",\"pid\":{},\"rows\":{},\"frames\":{}}}",
                mode, pid, matched, frames
            );
            let _ = io::stdout().flush();
            destroy_bench_window(bw);
        }

        "update-single" => {
            let bw = create_bench_window(false);
            wait_for_frames(&bw.win, 1);

            let mut tmp = String::with_capacity(64);
            for it in 0..50 {
                tmp.clear();
                let _ = write!(&mut tmp, "Warm {}", it);
                bw.labels[25].set_text(&tmp);
            }
            let t0 = Instant::now();
            for it in 0..1000 {
                tmp.clear();
                let _ = write!(&mut tmp, "Tick {}", it);
                bw.labels[25].set_text(&tmp);
            }
            let dt_ns = t0.elapsed().as_nanos() as f64;
            let final_txt = bw.labels[25].text();
            if final_txt.as_str() != "Tick 999" {
                eprintln!("Verification failed: got '{}'", final_txt);
                std::process::exit(2);
            }
            println!(
                "BENCH_JSON:{{\"impl\":\"rust-gtk4\",\"mode\":\"update-single\",\"iters\":1000,\"total_ms\":{:.4},\"mean_us\":{:.4},\"final_text\":\"{}\"}}",
                dt_ns / 1e6,
                dt_ns / 1e6,
                final_txt
            );
            let _ = io::stdout().flush();
            destroy_bench_window(bw);
        }

        "update-batch50" => {
            let bw = create_bench_window(false);
            wait_for_frames(&bw.win, 1);

            let mut tmp = String::with_capacity(64);
            for it in 0..50 {
                for j in 0..50 {
                    tmp.clear();
                    let _ = write!(&mut tmp, "Warm {} iter {}", j, it);
                    bw.labels[j].set_text(&tmp);
                }
            }
            let t0 = Instant::now();
            for it in 0..1000 {
                for j in 0..50 {
                    tmp.clear();
                    let _ = write!(&mut tmp, "Row {} iter {}", j, it);
                    bw.labels[j].set_text(&tmp);
                }
            }
            let dt_ns = t0.elapsed().as_nanos() as f64;
            let final_txt = bw.labels[49].text();
            if final_txt.as_str() != "Row 49 iter 999" {
                eprintln!("Verification failed: got '{}'", final_txt);
                std::process::exit(2);
            }
            println!(
                "BENCH_JSON:{{\"impl\":\"rust-gtk4\",\"mode\":\"update-batch50\",\"iters\":1000,\"total_ms\":{:.4},\"mean_us\":{:.4},\"final_text\":\"{}\"}}",
                dt_ns / 1e6,
                dt_ns / 1e6,
                final_txt
            );
            let _ = io::stdout().flush();
            destroy_bench_window(bw);
        }

        "vlist-100k" => {
            let bw = create_bench_window(true);
            wait_for_frames(&bw.win, 1);
            let vlist = bw.vlist.as_ref().unwrap();

            let mut buf = Vec::new();
            let q_err = opaque_str("ERR");
            let q_vulk = opaque_str("vulkan");

            // Warmup compute
            let mut m_err = filter_corpus(q_err, &mut buf);
            let len_err = buf.len();
            let mut m_vulk = filter_corpus(q_vulk, &mut buf);
            let len_vulk = buf.len();
            if m_err != 5000 || m_vulk != 16667 || len_err != 618403 || len_vulk != 2101728 {
                eprintln!(
                    "Count/byte mismatch: err={} ({}) vulk={} ({})",
                    m_err, len_err, m_vulk, len_vulk
                );
                std::process::exit(3);
            }

            // Timed pure compute (5 runs each)
            let mut err_compute_ns = 0u128;
            let mut vulk_compute_ns = 0u128;
            for _ in 0..5 {
                let t0 = Instant::now();
                m_err = filter_corpus(opaque_str("ERR"), &mut buf);
                err_compute_ns += t0.elapsed().as_nanos();
                if m_err != 5000 {
                    std::process::exit(3);
                }

                let t0 = Instant::now();
                m_vulk = filter_corpus(opaque_str("vulkan"), &mut buf);
                vulk_compute_ns += t0.elapsed().as_nanos();
                if m_vulk != 16667 {
                    std::process::exit(3);
                }
            }

            // Warmup full filter + GtkListView refresh
            filter_corpus(opaque_str("ERR"), &mut buf);
            vlist.set_rows(&buf);
            drain_main_context();
            filter_corpus(opaque_str("vulkan"), &mut buf);
            vlist.set_rows(&buf);
            drain_main_context();

            // Timed full filter + GtkListView refresh (5 runs each)
            let mut err_full_ns = 0u128;
            let mut vulk_full_ns = 0u128;
            for _ in 0..5 {
                let t0 = Instant::now();
                m_err = filter_corpus(opaque_str("ERR"), &mut buf);
                vlist.set_rows(&buf);
                drain_main_context();
                err_full_ns += t0.elapsed().as_nanos();
                if m_err != 5000 {
                    std::process::exit(3);
                }

                let t0 = Instant::now();
                m_vulk = filter_corpus(opaque_str("vulkan"), &mut buf);
                vlist.set_rows(&buf);
                drain_main_context();
                vulk_full_ns += t0.elapsed().as_nanos();
                if m_vulk != 16667 {
                    std::process::exit(3);
                }
            }

            println!(
                "BENCH_JSON:{{\"impl\":\"rust-gtk4\",\"mode\":\"vlist-100k\",\"matched_err\":{},\"matched_vulkan\":{},\"bytes_err\":{},\"bytes_vulkan\":{},\"compute_err_ms\":{:.4},\"compute_vulkan_ms\":{:.4},\"full_err_ms\":{:.4},\"full_vulkan_ms\":{:.4}}}",
                m_err,
                m_vulk,
                len_err,
                len_vulk,
                err_compute_ns as f64 / 5e6,
                vulk_compute_ns as f64 / 5e6,
                err_full_ns as f64 / 5e6,
                vulk_full_ns as f64 / 5e6
            );
            let _ = io::stdout().flush();
            destroy_bench_window(bw);
        }

        other => {
            eprintln!("Unknown mode: {}", other);
            std::process::exit(1);
        }
    }
}
