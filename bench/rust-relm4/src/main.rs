use std::cell::{Cell, RefCell};
use std::fmt::Write as FmtWrite;
use std::hint::black_box;
use std::io::{self, Write as IoWrite};
use std::rc::Rc;
use std::time::{Duration, Instant};

use memchr::memmem::Finder;
use relm4::adw::prelude::*;
use relm4::gtk::{gio, glib, pango};
use relm4::prelude::*;
use relm4::{adw, gtk, ComponentParts, ComponentSender, SimpleComponent};

// ============================================================================
// Shared deterministic 100,000-row synthetic log corpus (identical to bench/c/main.c)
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
    let mut pos = tmp.len();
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
    out.clear();
    let q = black_box(query.as_bytes());
    let has_query = !q.is_empty();
    let finder = Finder::new(q);
    let mut matched = 0u64;

    const SEP1: &[u8] = b"\t#";
    const SEP2: &[u8] = b"  [";
    const SEP3: &[u8] = b"]  ";
    const SEP4: &[u8] = b"\tframe_latency=";
    const SEP5: &[u8] = b"\xc2\xb5s  \xc2\xb7  zero-unsafe SoA row\n";

    for i in 0..CORPUS_ROWS {
        let lvl = synthetic_level(i);
        let sub = SUBS[(i % 6) as usize];
        let msg = MSGS[(i % 5) as usize];

        let q_ok = if has_query {
            finder.find(sub).is_some()
                || finder.find(msg).is_some()
                || finder.find(lvl).is_some()
        } else {
            true
        };

        if q_ok {
            matched += 1;
            let us = 12 + ((i.wrapping_mul(37)) % 480);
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
    string_list: gtk::StringList,
    row_count: u32,
    offsets: Vec<u32>,
    lengths: Vec<u32>,
    arena: Vec<u8>,
}

fn vlist_set_rows(state: &RefCell<VListState>, bytes: Vec<u8>) {
    let (sl, old_count, count) = {
        let mut st = state.borrow_mut();
        let old_count = st.row_count;
        let bytes_len = bytes.len();
        let mut count: u32 = 0;

        st.offsets.clear();
        st.lengths.clear();

        if bytes_len > 0 {
            let mut start = 0usize;
            for (i, &b) in bytes.iter().enumerate() {
                if b == b'\n' {
                    st.offsets.push(start as u32);
                    st.lengths.push((i - start) as u32);
                    start = i + 1;
                    count += 1;
                }
            }
            if start < bytes_len {
                st.offsets.push(start as u32);
                st.lengths.push((bytes_len - start) as u32);
                count += 1;
            }
        }

        st.arena = bytes;
        st.row_count = count;
        (st.string_list.clone(), old_count, count)
    };

    let ptrs: Vec<&str> = vec![""; count as usize];
    sl.splice(0, old_count, &ptrs);
}

impl VListState {
    fn new(string_list: gtk::StringList) -> Self {
        Self {
            string_list,
            row_count: 0,
            offsets: Vec::new(),
            lengths: Vec::new(),
            arena: Vec::new(),
        }
    }
}

fn vlist_new() -> (gtk::ListView, Rc<RefCell<VListState>>) {
    let sl = gtk::StringList::new(&[]);
    let sel = gtk::SingleSelection::new(Some(sl.clone()));
    let fac = gtk::SignalListItemFactory::new();
    let state = Rc::new(RefCell::new(VListState::new(sl)));

    fac.connect_setup(|_, obj| {
        let item = obj
            .downcast_ref::<gtk::ListItem>()
            .expect("setup obj is ListItem");
        let row = gtk::Box::new(gtk::Orientation::Horizontal, 12);
        row.set_margin_top(6);
        row.set_margin_bottom(6);
        row.set_margin_start(12);
        row.set_margin_end(12);

        let badge = gtk::Label::new(Some(""));
        badge.set_valign(gtk::Align::Center);
        row.append(&badge);

        let text_col = gtk::Box::new(gtk::Orientation::Vertical, 2);
        text_col.set_hexpand(true);
        let title = gtk::Label::new(Some(""));
        title.set_xalign(0.0);
        title.set_ellipsize(pango::EllipsizeMode::End);
        title.add_css_class("heading");
        let sub = gtk::Label::new(Some(""));
        sub.set_xalign(0.0);
        sub.set_ellipsize(pango::EllipsizeMode::End);
        sub.add_css_class("dim-label");
        sub.add_css_class("caption");
        text_col.append(&title);
        text_col.append(&sub);
        row.append(&text_col);

        item.set_child(Some(&row));
    });

    let state_bind = state.clone();
    fac.connect_bind(move |_, obj| {
        let item = obj
            .downcast_ref::<gtk::ListItem>()
            .expect("bind obj is ListItem");
        let Some(row_widget) = item.child() else {
            return;
        };
        let Some(row) = row_widget.downcast_ref::<gtk::Box>() else {
            return;
        };
        let pos = item.position() as usize;
        let st = state_bind.borrow();
        if pos >= st.row_count as usize {
            return;
        }
        let start = st.offsets[pos] as usize;
        let len = st.lengths[pos] as usize;
        let line = &st.arena[start..start + len];
        let Ok(text) = std::str::from_utf8(line) else {
            return;
        };

        let mut parts = text.splitn(3, '\t');
        let (s_badge, s_title, s_sub) = match (parts.next(), parts.next(), parts.next()) {
            (Some(b), Some(t), Some(s)) => (b, t, s),
            (Some(b), Some(t), None) => (b, t, ""),
            (Some(t), None, None) => ("", t, ""),
            _ => ("", "", ""),
        };

        if let Some(badge) = row.first_child().and_then(|w| w.downcast::<gtk::Label>().ok()) {
            badge.set_text(s_badge);
        }
        if let Some(text_col) = row.last_child().and_then(|w| w.downcast::<gtk::Box>().ok()) {
            if let Some(title) = text_col
                .first_child()
                .and_then(|w| w.downcast::<gtk::Label>().ok())
            {
                title.set_text(s_title);
            }
            if let Some(sub) = text_col
                .last_child()
                .and_then(|w| w.downcast::<gtk::Label>().ok())
            {
                sub.set_text(s_sub);
            }
        }
    });

    let lv = gtk::ListView::new(Some(sel), Some(fac));
    lv.set_single_click_activate(true);
    lv.set_hexpand(true);
    lv.set_vexpand(true);
    (lv, state)
}

// ============================================================================
// Relm4 Component (idiomatic SimpleComponent + view! + #[tracker::track])
// ============================================================================
#[derive(Debug)]
enum AppMsg {
    WarmSingle(u32),
    Tick(u32),
    WarmBatch50(u32),
    Batch50(u32),
    SetVListRows(Vec<u8>),
}

struct BenchInit {
    app: adw::Application,
    include_vlist: bool,
}

#[tracker::track]
struct BenchApp {
    label25: String,
    labels: [String; 50],
    #[do_not_track]
    vlist_state: Option<Rc<RefCell<VListState>>>,
}

#[relm4::component]
impl SimpleComponent for BenchApp {
    type Init = BenchInit;
    type Input = AppMsg;
    type Output = ();

    view! {
        #[root]
        adw::ApplicationWindow {
            set_title: Some("Benchmark Relm4"),
            set_default_size: (800, 600),
            set_resizable: false,
            set_size_request: (800, 600),

            #[name(toolbar_view)]
            adw::ToolbarView {
                add_top_bar = &adw::HeaderBar {
                    #[wrap(Some)]
                    set_title_widget = &adw::WindowTitle {
                        set_title: "Benchmark Relm4",
                        set_subtitle: "GTK4 + Libadwaita",
                    },
                },

                #[name(scrolled)]
                #[wrap(Some)]
                set_content = &gtk::ScrolledWindow {
                    set_hscrollbar_policy: gtk::PolicyType::Automatic,
                    set_vscrollbar_policy: gtk::PolicyType::Automatic,
                    set_hexpand: true,
                    set_vexpand: true,

                    gtk::Box {
                        set_orientation: gtk::Orientation::Vertical,
                        set_spacing: 4,

                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[0] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[1] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[2] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[3] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[4] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[5] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[6] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[7] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[8] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[9] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[10] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[11] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[12] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[13] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[14] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[15] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[16] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[17] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[18] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[19] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[20] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[21] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[22] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[23] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[24] },
                        #[name(label_25)]
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_label25()"] set_text: &model.label25 },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[26] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[27] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[28] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[29] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[30] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[31] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[32] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[33] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[34] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[35] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[36] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[37] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[38] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[39] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[40] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[41] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[42] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[43] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[44] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[45] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[46] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[47] },
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[48] },
                        #[name(label_49)]
                        gtk::Label { set_xalign: 0.0, #[track = "model.changed_labels()"] set_text: &model.labels[49] },
                    },
                },
            },
        }
    }

    fn init(
        init: Self::Init,
        root: Self::Root,
        _sender: ComponentSender<Self>,
    ) -> ComponentParts<Self> {
        root.set_application(Some(&init.app));

        let labels: [String; 50] = std::array::from_fn(|i| format!("Row {i}"));
        let label25 = labels[25].clone();

        let mut model = BenchApp {
            label25,
            labels,
            vlist_state: None,
            tracker: 0,
        };

        let widgets = view_output!();

        if init.include_vlist {
            let scrolled = &widgets.scrolled;
            widgets.toolbar_view.set_content(gtk::Widget::NONE);
            scrolled.set_vexpand(false);
            scrolled.set_size_request(-1, 180);

            let outer = gtk::Box::new(gtk::Orientation::Vertical, 0);
            outer.append(scrolled);

            let vl_scroll = gtk::ScrolledWindow::new();
            vl_scroll.set_hscrollbar_policy(gtk::PolicyType::Automatic);
            vl_scroll.set_vscrollbar_policy(gtk::PolicyType::Automatic);
            vl_scroll.set_hexpand(true);
            vl_scroll.set_vexpand(true);

            let (lv, state) = vlist_new();
            vl_scroll.set_child(Some(&lv));
            outer.append(&vl_scroll);

            widgets.toolbar_view.set_content(Some(&outer));
            model.vlist_state = Some(state);
        }

        ComponentParts { model, widgets }
    }

    fn update(&mut self, msg: Self::Input, _sender: ComponentSender<Self>) {
        self.reset();
        match msg {
            AppMsg::WarmSingle(it) => {
                let s = self.get_mut_label25();
                s.clear();
                let _ = write!(s, "Warm {it}");
            }
            AppMsg::Tick(it) => {
                let s = self.get_mut_label25();
                s.clear();
                let _ = write!(s, "Tick {it}");
            }
            AppMsg::WarmBatch50(it) => {
                {
                    let s25 = self.get_mut_label25();
                    s25.clear();
                    let _ = write!(s25, "Warm 25 iter {it}");
                }
                let labels = self.get_mut_labels();
                for (j, s) in labels.iter_mut().enumerate() {
                    if j == 25 {
                        continue;
                    }
                    s.clear();
                    let _ = write!(s, "Warm {j} iter {it}");
                }
            }
            AppMsg::Batch50(it) => {
                {
                    let s25 = self.get_mut_label25();
                    s25.clear();
                    let _ = write!(s25, "Row 25 iter {it}");
                }
                let labels = self.get_mut_labels();
                for (j, s) in labels.iter_mut().enumerate() {
                    if j == 25 {
                        continue;
                    }
                    s.clear();
                    let _ = write!(s, "Row {j} iter {it}");
                }
            }
            AppMsg::SetVListRows(bytes) => {
                if let Some(st) = &self.vlist_state {
                    vlist_set_rows(st, bytes);
                }
            }
        }
    }
}

// ============================================================================
// Frame tick wait & GLib MainContext helpers
// ============================================================================
fn drain_main_context() {
    let ctx = glib::MainContext::default();
    while ctx.pending() {
        ctx.iteration(false);
    }
}

fn wait_for_frames(win: &adw::ApplicationWindow, target_frames: i32) -> i32 {
    let ticks = Rc::new(Cell::new(0i32));
    let ticks_cb = ticks.clone();
    let tick_id = win.add_tick_callback(move |_, _| {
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
    tick_id.remove();
    ticks.get()
}

fn create_app() -> (adw::Application, gio::ApplicationHoldGuard) {
    adw::init().expect("adw::init failed");
    let app = adw::Application::builder()
        .application_id("org.bench.rust_relm4")
        .flags(gio::ApplicationFlags::NON_UNIQUE)
        .build();
    app.register(None::<&gio::Cancellable>)
        .expect("g_application_register failed");
    let hold = app.hold();
    (app, hold)
}

fn destroy_window(win: &adw::ApplicationWindow, hold: gio::ApplicationHoldGuard) {
    win.close();
    drain_main_context();
    drop(hold);
}

fn main() {
    let t_entry = Instant::now();

    let mut mode = String::from("startup");
    let mut args = std::env::args().skip(1);
    while let Some(arg) = args.next() {
        if arg == "--mode"
            && let Some(val) = args.next()
        {
            mode = val;
        }
    }

    match mode.as_str() {
        "startup" => {
            let (app, hold) = create_app();
            let controller = BenchApp::builder().launch(BenchInit {
                app,
                include_vlist: false,
            });
            let frames = wait_for_frames(controller.widget(), 1);
            let elapsed_ms = t_entry.elapsed().as_secs_f64() * 1e3;
            let w = controller.widget().width();
            let h = controller.widget().height();
            println!(
                "BENCH_JSON:{{\"impl\":\"rust-relm4\",\"mode\":\"startup\",\"elapsed_ms\":{elapsed_ms:.3},\"width\":{w},\"height\":{h},\"frames\":{frames}}}"
            );
            let _ = io::stdout().flush();
            destroy_window(controller.widget(), hold);
        }

        "rss-hold" | "rss-base" => {
            let is_hold = mode == "rss-hold";
            let (app, hold) = create_app();
            let controller = BenchApp::builder().launch(BenchInit {
                app,
                include_vlist: is_hold,
            });
            let matched = if is_hold {
                let mut buf = Vec::with_capacity(16 * 1024 * 1024);
                let m = filter_corpus(black_box(""), &mut buf);
                controller.emit(AppMsg::SetVListRows(buf));
                drain_main_context();
                m
            } else {
                0
            };

            let frames = wait_for_frames(controller.widget(), 5);
            let pid = std::process::id();
            println!("PID:{pid} READY");
            let _ = io::stdout().flush();

            let hold_end = Instant::now() + Duration::from_millis(1500);
            while Instant::now() < hold_end {
                drain_main_context();
                std::thread::sleep(Duration::from_millis(20));
            }
            println!(
                "BENCH_JSON:{{\"impl\":\"rust-relm4\",\"mode\":\"{mode}\",\"pid\":{pid},\"rows\":{matched},\"frames\":{frames}}}"
            );
            let _ = io::stdout().flush();
            destroy_window(controller.widget(), hold);
        }

        "update-single" => {
            let (app, hold) = create_app();
            let controller = BenchApp::builder().launch(BenchInit {
                app,
                include_vlist: false,
            });
            wait_for_frames(controller.widget(), 1);

            for it in 0..50u32 {
                controller.emit(AppMsg::WarmSingle(it));
                drain_main_context();
            }
            let t0 = Instant::now();
            for it in 0..1000u32 {
                controller.emit(AppMsg::Tick(it));
                drain_main_context();
            }
            let dt = t0.elapsed();
            let total_ms = dt.as_secs_f64() * 1e3;
            let mean_us = dt.as_secs_f64() * 1e6 / 1000.0;

            let final_txt = controller.widgets().label_25.text().to_string();
            if final_txt != "Tick 999" {
                eprintln!("Verification failed: got '{final_txt}'");
                std::process::exit(2);
            }
            println!(
                "BENCH_JSON:{{\"impl\":\"rust-relm4\",\"mode\":\"update-single\",\"iters\":1000,\"total_ms\":{total_ms:.4},\"mean_us\":{mean_us:.4},\"final_text\":\"{final_txt}\"}}"
            );
            let _ = io::stdout().flush();
            destroy_window(controller.widget(), hold);
        }

        "update-batch50" => {
            let (app, hold) = create_app();
            let controller = BenchApp::builder().launch(BenchInit {
                app,
                include_vlist: false,
            });
            wait_for_frames(controller.widget(), 1);

            for it in 0..50u32 {
                controller.emit(AppMsg::WarmBatch50(it));
                drain_main_context();
            }
            let t0 = Instant::now();
            for it in 0..1000u32 {
                controller.emit(AppMsg::Batch50(it));
                drain_main_context();
            }
            let dt = t0.elapsed();
            let total_ms = dt.as_secs_f64() * 1e3;
            let mean_us = dt.as_secs_f64() * 1e6 / 1000.0;

            let final_txt = controller.widgets().label_49.text().to_string();
            if final_txt != "Row 49 iter 999" {
                eprintln!("Verification failed: got '{final_txt}'");
                std::process::exit(2);
            }
            println!(
                "BENCH_JSON:{{\"impl\":\"rust-relm4\",\"mode\":\"update-batch50\",\"iters\":1000,\"total_ms\":{total_ms:.4},\"mean_us\":{mean_us:.4},\"final_text\":\"{final_txt}\"}}"
            );
            let _ = io::stdout().flush();
            destroy_window(controller.widget(), hold);
        }

        "vlist-100k" => {
            let (app, hold) = create_app();
            let controller = BenchApp::builder().launch(BenchInit {
                app,
                include_vlist: true,
            });
            wait_for_frames(controller.widget(), 1);

            let mut buf = Vec::with_capacity(262_144);
            let mut m_err = filter_corpus(black_box("ERR"), &mut buf);
            let len_err = buf.len();
            let mut m_vulk = filter_corpus(black_box("vulkan"), &mut buf);
            let len_vulk = buf.len();

            if m_err != 5000 || m_vulk != 16667 || len_err != 618_403 || len_vulk != 2_101_728 {
                eprintln!(
                    "Verification mismatch: err={m_err} ({len_err}B) vulk={m_vulk} ({len_vulk}B)"
                );
                std::process::exit(3);
            }

            // Timed pure compute (5 runs each)
            let mut err_compute_ns = 0f64;
            let mut vulk_compute_ns = 0f64;
            for _ in 0..5 {
                let t0 = Instant::now();
                m_err = filter_corpus(black_box("ERR"), &mut buf);
                err_compute_ns += t0.elapsed().as_nanos() as f64;
                assert_eq!(m_err, 5000);

                let t0 = Instant::now();
                m_vulk = filter_corpus(black_box("vulkan"), &mut buf);
                vulk_compute_ns += t0.elapsed().as_nanos() as f64;
                assert_eq!(m_vulk, 16667);
            }

            // Warmup full filter + Relm4 Msg::SetVListRows + GtkListView refresh
            let mut wbuf = Vec::with_capacity(262_144);
            filter_corpus(black_box("ERR"), &mut wbuf);
            controller.emit(AppMsg::SetVListRows(wbuf));
            drain_main_context();

            let mut wbuf = Vec::with_capacity(262_144);
            filter_corpus(black_box("vulkan"), &mut wbuf);
            controller.emit(AppMsg::SetVListRows(wbuf));
            drain_main_context();

            // Timed full filter + Relm4 Msg::SetVListRows + GtkListView refresh (5 runs each)
            let mut err_full_ns = 0f64;
            let mut vulk_full_ns = 0f64;
            for _ in 0..5 {
                let t0 = Instant::now();
                let mut fbuf = Vec::with_capacity(262_144);
                m_err = filter_corpus(black_box("ERR"), &mut fbuf);
                controller.emit(AppMsg::SetVListRows(fbuf));
                drain_main_context();
                err_full_ns += t0.elapsed().as_nanos() as f64;
                assert_eq!(m_err, 5000);

                let t0 = Instant::now();
                let mut fbuf = Vec::with_capacity(262_144);
                m_vulk = filter_corpus(black_box("vulkan"), &mut fbuf);
                controller.emit(AppMsg::SetVListRows(fbuf));
                drain_main_context();
                vulk_full_ns += t0.elapsed().as_nanos() as f64;
                assert_eq!(m_vulk, 16667);
            }

            let compute_err_ms = err_compute_ns / 5e6;
            let compute_vulkan_ms = vulk_compute_ns / 5e6;
            let full_err_ms = err_full_ns / 5e6;
            let full_vulkan_ms = vulk_full_ns / 5e6;
            println!(
                "BENCH_JSON:{{\"impl\":\"rust-relm4\",\"mode\":\"vlist-100k\",\"matched_err\":{m_err},\"matched_vulkan\":{m_vulk},\"bytes_err\":{len_err},\"bytes_vulkan\":{len_vulk},\"compute_err_ms\":{compute_err_ms:.4},\"compute_vulkan_ms\":{compute_vulkan_ms:.4},\"full_err_ms\":{full_err_ms:.4},\"full_vulkan_ms\":{full_vulkan_ms:.4}}}"
            );
            let _ = io::stdout().flush();
            destroy_window(controller.widget(), hold);
        }

        _ => {
            eprintln!("Unknown mode: {mode}");
            std::process::exit(1);
        }
    }
}
