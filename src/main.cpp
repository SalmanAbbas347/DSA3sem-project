// ============================================================================
//  main.cpp  =  THE WINDOW (panels, lists and buttons around the map)
//
//  The whole project has only 3 code files:
//    backend/Backend.h -> BRAIN: decides the route (all the DSA)
//    gui/Gui.h         -> MAP: draws the map and the truck
//    main.cpp          -> WINDOW: this file. Side panels and buttons.
//
//  This file does no route calculation. It only shows things
//  and tells the backend/GUI when you click something.
// ============================================================================
#include "gui/Gui.h"

using namespace std;

// The whole look of the UI in one Qt stylesheet (CSS-like): dark navy glass
// cards with rounded corners, teal gradient for the main button, etc.
// The map's Dark style is colour-graded to this same navy so they match.
static const char* STYLE = R"(
QFrame#card { background: rgba(15,23,42,0.90); border: 1px solid rgba(148,163,184,0.20); border-radius: 18px; }
QLabel { color: #e2e8f0; font-size: 13px; background: transparent; }
QLabel#title { font-size: 19px; font-weight: 700; color: #f8fafc; }
QLabel#muted { color: #94a3b8; font-size: 11px; }
QLabel#stat  { font-size: 22px; font-weight: 700; color: #5eead4; }
QPushButton { background: rgba(51,65,85,0.95); color: #e2e8f0; border: none; border-radius: 11px; padding: 10px 14px; font-weight: 600; }
QPushButton:hover { background: rgba(71,85,105,1); }
QPushButton#primary { color: #042f2e; font-size: 14px; background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #2dd4bf, stop:1 #22d3ee); }
QPushButton#primary:hover { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #5eead4, stop:1 #67e8f9); }
QPushButton#primary:disabled { background: rgba(51,65,85,0.95); color: #64748b; }
QPushButton#round { border-radius: 19px; min-width: 38px; max-width: 38px; min-height: 38px; max-height: 38px; padding: 0; font-size: 18px; }
QLineEdit { background: rgba(51,65,85,0.95); color: #f1f5f9; border: 1px solid rgba(148,163,184,0.35); border-radius: 10px; padding: 8px 11px; font-size: 13px; }
QListWidget { background: transparent; border: none; color: #e2e8f0; font-size: 13px; outline: 0; }
QListWidget::item { padding: 9px 10px; border-radius: 9px; margin: 2px 0; }
QListWidget::item:hover { background: rgba(51,65,85,0.85); }
QMenu { background: #0f172a; color: #e2e8f0; border: 1px solid #334155; border-radius: 10px; padding: 6px; }
QMenu::item { padding: 8px 24px 8px 12px; border-radius: 6px; }
QMenu::item:selected { background: #14b8a6; color: #042f2e; }
QMenu::item:disabled { color: #94a3b8; }
QMenu::separator { height: 1px; background: #334155; margin: 5px 6px; }
)";

// card: makes a floating dark glass panel for the window.
static QFrame* card(QWidget* parent) {
    auto* f = new QFrame(parent);
    f->setObjectName("card");
    auto* s = new QGraphicsDropShadowEffect(f);
    s->setBlurRadius(32); s->setOffset(0, 6); s->setColor(QColor(0, 0, 0, 150));
    f->setGraphicsEffect(s);
    return f;
}
// text: makes a label with the given text and style name.
static QLabel* text(const QString& t, const char* name = nullptr) {
    auto* l = new QLabel(t);
    if (name) l->setObjectName(name);
    return l;
}

// main: builds the window, panels and buttons, then runs the app.
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("WasteRoute");
    app.setStyle("Fusion");
    app.setStyleSheet(STYLE);

    // The model (all sectors + graph) and the map widget that draws it.
    City city;
    MapView map(city);
    map.setWindowTitle("Islamabad Smart Waste Collection & Route Optimization");
    map.resize(1360, 820);

    // --- floating card: title + stats (top-left) ---
    // Shows: number of pending requests, planned route length, and ETA.
    // --- floating card: title + stats (top-left) ---
    auto* info = card(&map);
    info->setFixedWidth(310);
    auto* il = new QVBoxLayout(info);
    il->setContentsMargins(20, 18, 20, 18);
    il->addWidget(text("Islamabad Waste Ops", "title"));
    il->addWidget(text(QString("All %1 sectors · Dijkstra · priority queue · hash table")
                           .arg((int)city.sectors.size() - 1), "muted"));
    il->addSpacing(10);
    auto* stats = new QHBoxLayout;
    QLabel *nPend = text("0", "stat"), *nKm = text("—", "stat"), *nEta = text("—", "stat");
    // column: makes one stat block (big value + small caption).
    auto column = [&](QLabel* v, const char* cap) {
        auto* c = new QVBoxLayout; c->setSpacing(0);
        c->addWidget(v); c->addWidget(text(cap, "muted")); stats->addLayout(c);
    };
    column(nPend, "Pending"); column(nKm, "Route km"); column(nEta, "ETA");
    il->addLayout(stats);

    // --- floating card: all sectors + priority queue + actions (right) ---
    // Top half: searchable list of ALL 72 sectors -- click one to add a
    // garbage request. Bottom half: the priority queue (most urgent first),
    // exactly as drained from the binary heap in backend/Backend.h. Then the buttons:
    // Plan optimal route / Random demo / Clear.
    // --- floating card: all sectors + priority queue + actions (right) ---
    auto* side = card(&map);
    auto* sl = new QVBoxLayout(side);
    sl->setContentsMargins(18, 18, 18, 18);
    sl->addWidget(text("All sectors", "title"));
    sl->addWidget(text(QString("%1 sectors, B-17 to I-18 — click one (or its pin\non the map) to add a garbage request")
                           .arg((int)city.sectors.size() - 1), "muted"));
    auto* search = new QLineEdit;
    search->setPlaceholderText("Search sector, e.g. G-11");
    search->setClearButtonEnabled(true);
    sl->addWidget(search);
    auto* sectors = new QListWidget;                 // every sector, B -> I
    sectors->setFocusPolicy(Qt::NoFocus);
    sectors->setStyleSheet("QListWidget::item { padding: 5px 10px; }");
    for (int i = 1; i < (int)city.sectors.size(); i++) {
        auto* it = new QListWidgetItem(QString::fromStdString(city.sectors[i].name));
        it->setData(Qt::UserRole, i);
        sectors->addItem(it);
    }
    sl->addWidget(sectors, 3);
    sl->addSpacing(6);
    sl->addWidget(text("Priority queue", "title"));
    sl->addWidget(text("Urgent first · en-route pickups on the way", "muted"));
    auto* list = new QListWidget;
    list->setFocusPolicy(Qt::NoFocus);
    sl->addWidget(list, 2);
    auto* plan = new QPushButton("Plan optimal route");
    plan->setObjectName("primary");
    plan->setCursor(Qt::PointingHandCursor);
    sl->addWidget(plan);
    auto* row = new QHBoxLayout;
    auto* demo = new QPushButton("Random demo");
    auto* clear = new QPushButton("Clear");
    row->addWidget(demo); row->addWidget(clear);
    sl->addLayout(row);

    // --- floating card: legend (bottom-centre) ---
    // Colour key: urgency 1..5, plain sector pin, and the truck stand.
    // --- floating card: legend (bottom-centre) ---
    auto* legend = card(&map);
    auto* ll = new QHBoxLayout(legend);
    ll->setContentsMargins(18, 10, 18, 10);
    QString html;
    for (int u = 1; u <= 5; u++)
        html += QString("<span style='color:%1'>●</span> %2 &nbsp;&nbsp; ").arg(urgencyColor(u).name(), urgencyName(u));
    html += "<span style='color:#14b8a6'>●</span> Sector &nbsp;&nbsp; <span style='color:#38bdf8'>■</span> Truck stand";
    ll->addWidget(text(html));

    // --- floating card: zoom / map style (bottom-left) ---
    // Buttons: zoom in (+), zoom out (-), fit all sectors, cycle map style.
    // --- floating card: zoom / map style (bottom-left) ---
    auto* tools = card(&map);
    auto* tl = new QHBoxLayout(tools);
    tl->setContentsMargins(10, 10, 10, 10);
    // round: makes a round icon button with a tooltip.
    auto round = [&](const QString& t, const QString& tip) {
        auto* b = new QPushButton(t); b->setObjectName("round"); b->setToolTip(tip);
        b->setCursor(Qt::PointingHandCursor); tl->addWidget(b); return b;
    };
    auto* zin = round("+", "Zoom in");
    auto* zout = round("−", "Zoom out");
    auto* fit = round("◎", "Fit all sectors");
    auto* styleBtn = round("Map", "Change map style: Dark / Light / Satellite / Streets");
    styleBtn->setStyleSheet("font-size: 11px; font-weight: 700;");
    auto* styleName = text(map.styleName(), "muted");
    tl->addWidget(styleName);

    // refresh: redraws both lists from the current requests.
    auto refresh = [&] {
        list->clear();
        // >>> DSA TOPIC: PRIORITY QUEUE displayed -- most urgent sector first
        auto reqs = city.byPriority();
        int k = 1;
        for (auto& r : reqs) {
            auto* it = new QListWidgetItem(dot(urgencyColor(r.urgency)),
                QString("%1.   %2    ·    %3").arg(k++).arg(QString::fromStdString(city.sectors[r.sector].name), urgencyName(r.urgency)));
            it->setData(Qt::UserRole, r.sector);
            list->addItem(it);
        }
        if (reqs.empty()) {
            auto* it = new QListWidgetItem("Pick a sector above or click\nits pin on the map");
            it->setFlags(Qt::NoItemFlags);
            list->addItem(it);
        }
        for (int k = 0; k < sectors->count(); k++) {   // mark chosen sectors in the full list
            auto* it = sectors->item(k);
            int node = it->data(Qt::UserRole).toInt();
            // >>> DSA TOPIC: HASH TABLE lookup -- is this sector requested?
            int u = city.requests.get(city.sectors[node].name, 0);
            QString name = QString::fromStdString(city.sectors[node].name);
            it->setText(u ? name + "    ·    " + urgencyName(u) : name);
            it->setIcon(u ? dot(urgencyColor(u)) : QIcon());
        }
        nPend->setText(QString::number(reqs.size()));
        nKm->setText("—"); nEta->setText("—");
        plan->setEnabled(!reqs.empty());
    };
    // place: positions all floating cards over the map.
    auto place = [&] {
        info->move(18, 18);
        side->setFixedSize(330, map.height() - 36);
        side->move(map.width() - side->width() - 18, 18);
        legend->adjustSize(); tools->adjustSize();
        legend->move((map.width() - legend->width()) / 2, map.height() - legend->height() - 22);
        tools->move(18, map.height() - tools->height() - 22);
    };

    // --- signal wiring: connect user actions to behaviour ---
    // e.g. clicking "Plan optimal route" calls MapView::planRoute(), which
    // asks backend/Backend.h for the route; routePlanned() then updates km + ETA here
    // (ETA assumes 25 km/h average speed plus 3 minutes per collection).
    QObject::connect(&map, &MapView::changed, refresh);
    QObject::connect(&map, &MapView::resized, place);
    QObject::connect(&map, &MapView::routePlanned, [&](double km, int stops) {
        int mins = int(km / 25.0 * 60 + stops * 3);             // 25 km/h average + 3 min per stop
        nKm->setText(QString::number(km, 'f', 1));
        nEta->setText(mins >= 60 ? QString("%1h %2m").arg(mins / 60).arg(mins % 60, 2, 10, QChar('0')) : QString("%1 min").arg(mins));
    });
    QObject::connect(plan, &QPushButton::clicked, &map, &MapView::planRoute);
    QObject::connect(demo, &QPushButton::clicked, &map, &MapView::randomDemo);
    QObject::connect(clear, &QPushButton::clicked, &map, &MapView::clearAll);
    QObject::connect(zin, &QPushButton::clicked, [&] { map.zoomBy(0.5); });
    QObject::connect(zout, &QPushButton::clicked, [&] { map.zoomBy(-0.5); });
    QObject::connect(styleBtn, &QPushButton::clicked, [&] {
        styleName->setText(map.cycleStyle());
        place();
    });
    QObject::connect(list, &QListWidget::itemClicked, [&](QListWidgetItem* it) {
        if (it->data(Qt::UserRole).isValid()) map.focusNode(it->data(Qt::UserRole).toInt());
    });
    QObject::connect(fit, &QPushButton::clicked, &map, &MapView::fitAll);
    QObject::connect(sectors, &QListWidget::itemClicked, [&](QListWidgetItem* it) {
        map.chooseSector(it->data(Qt::UserRole).toInt(), QCursor::pos());
    });
    QObject::connect(search, &QLineEdit::textChanged, [&](const QString& q) {
        for (int k = 0; k < sectors->count(); k++) {
            auto* it = sectors->item(k);
            int node = it->data(Qt::UserRole).toInt();
            it->setHidden(!QString::fromStdString(city.sectors[node].name)
                               .contains(q.trimmed(), Qt::CaseInsensitive));
        }
    });

    // Show the window, fill the lists once, position the cards, run.
    map.show();
    refresh();
    place();
    return app.exec();
}
