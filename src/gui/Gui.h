// ============================================================================
//  Gui.h  =  THE FACE of the project (the map you see on screen)
//
//  This file only DRAWS things and listens to the mouse.
//  It does NOT decide the route. The backend decides, this file shows.
//
//  What it draws:
//    - the real map of Islamabad (downloaded as small picture pieces
//      called "tiles", like Google Maps does)
//    - a pin and name for every sector
//    - the route line and the moving truck
//    - the green "Waste collected" popup
//
//  Mouse: drag = move map,  wheel = zoom,  click a pin = add request.
// ============================================================================
#pragma once
#include <QtNetwork>
#include <QtWidgets>
#include <cmath>
#include "../backend/Backend.h"

using namespace std;

// urgencyColor: colour for an urgency level (green = Low, red = Critical).
inline QColor urgencyColor(int u) {
    static const char* c[] = {"#22c55e", "#a3e635", "#facc15", "#fb923c", "#ef4444"};
    return QColor(c[qBound(1, u, 5) - 1]);
}
// urgencyName: name for an urgency level, e.g. 5 -> "Critical".
inline QString urgencyName(int u) {
    static const char* n[] = {"Low", "Normal", "Medium", "High", "Critical"};
    return n[qBound(1, u, 5) - 1];
}
// dot: makes a small coloured circle icon for menus and lists.
inline QIcon dot(const QColor& c) {
    QPixmap p(14, 14); p.fill(Qt::transparent);
    QPainter g(&p); g.setRenderHint(QPainter::Antialiasing);
    g.setBrush(c); g.setPen(Qt::NoPen); g.drawEllipse(1, 1, 12, 12);
    return QIcon(p);
}

// MapView: draws the map, sectors, route and truck; handles the mouse.
class MapView : public QWidget {
    Q_OBJECT
public:
    City& city;
    City::Plan plan;

    // Constructor: sets up the map and starts the truck animation timer.
    explicit MapView(City& c) : city(c) {
        setMouseTracking(true);
        setMinimumSize(900, 600);
        auto* dc = new QNetworkDiskCache;
        dc->setCacheDirectory(QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/tiles");
        net.setCache(dc);
        for (auto& n : city.sectors) { cLat += n.lat / city.sectors.size(); cLon += n.lon / city.sectors.size(); }
        connect(&timer, &QTimer::timeout, this, [this] {
            if (plan.totalKm <= 0) return;
            bool active = false;
            if (!routeDone) {                       // drive once, then stop at the stand
                truckKm += plan.totalKm / 350;
                if (truckKm >= plan.totalKm) { truckKm = plan.totalKm; routeDone = true; }
                while (nextStop < (int)plan.collections.size() && truckKm >= plan.collectionKm[nextStop]) {
                    popupNode = plan.collections[nextStop];   // truck reached this sector: collected!
                    popupT = 0;
                    nextStop++;
                }
                active = true;
            }
            if (popupNode >= 0) {                   // "waste collected" animation (~1.4 s)
                popupT += 0.04 / 1.4;
                if (popupT >= 1) popupNode = -1;
                active = true;
            }
            if (active) update();
        });
        timer.start(40);
    }

    // >>> DSA TOPIC: GREEDY + PRIORITY QUEUE + DIJKSTRA all run inside plan()
    // planRoute: asks the backend for a route and starts the truck.
    void planRoute() {
        plan = city.plan();          // backend decides the route
        truckKm = 0;                 // truck starts at the stand
        routeDone = false;
        nextStop = 0;
        popupNode = -1;
        emit routePlanned(plan.totalKm, (int)plan.collections.size());
        update();                    // redraw the map
    }
    // >>> DSA TOPIC: HASH TABLE clear -- delete all pending requests
    // clearAll: deletes every request and any drawn route.
    void clearAll() {
        city.requests.clear();
        resetRoute();
    }
    // randomDemo: creates 7 random requests for a quick demo.
    void randomDemo() {
        city.requests.clear();
        auto* r = QRandomGenerator::global();
        // Demo requests come from the developed core (series E-I, up to
        // number 13) so the demo route stays inside the built-up city;
        // every sector, including B-17 and I-18, can still be picked by hand.
        vector<int> core;
        for (int i = 1; i < (int)city.sectors.size(); i++)
            if (city.sectors[i].letter >= 'E' && city.sectors[i].number <= 13) core.push_back(i);
        for (int k = 0; k < 7; k++)
            // >>> DSA TOPIC: HASH TABLE insertion -- add a demo request
            city.requests.put(city.sectors[core[r->bounded((int)core.size())]].name, 1 + r->bounded(5));
        resetRoute();
    }
    // styleName: name of the current map style, e.g. "Dark".
    QString styleName() const {
        static const char* names[] = {"Dark", "Light", "Satellite", "Streets"};
        return names[style];
    }
    // cycleStyle: switches to the next map style and returns its name.
    QString cycleStyle() {                          // Dark -> Light -> Satellite -> Streets
        style = (style + 1) % 4;
        dark = (style == 0 || style == 2);          // white labels on dark / satellite
        update();
        return styleName();
    }
    // zoomBy: zooms the map in or out around the screen centre.
    void zoomBy(double zoomChange) {
        QPointF screenCentre(width() / 2.0, height() / 2.0);
        zoomAt(screenCentre, zoom + zoomChange);
    }
    // focusNode: flies the map to a sector and highlights it.
    void focusNode(int i) {
        cLat = city.sectors[i].lat; cLon = city.sectors[i].lon;
        if (zoom < 13.0) zoom = 13.0;               // close enough to see the sector
        update();
    }
    // chooseSector: flies to a sector and opens its urgency menu.
    void chooseSector(int sectorIndex, QPoint globalPos) {
        focusNode(sectorIndex);
        requestMenu(sectorIndex, globalPos);
    }
    // fitAll: zooms so every sector fits on the screen at once.
    void fitAll() {                                 // frame every sector, B-17 to I-18
        double a = 90, b = -90, c = 180, d = -180;
        for (auto& n : city.sectors) { a = min(a, n.lat); b = max(b, n.lat); c = min(c, n.lon); d = max(d, n.lon); }
        cLat = (a + b) / 2; cLon = (c + d) / 2;
        double availW = max(400.0, width() - 380.0);   // leave room for the side panel
        double zx = log2(availW * 360 / ((d - c) * 256));
        double zy = log2(max(300.0, height() - 150.0) / (wy(a, 0) - wy(b, 0)));
        zoom = qBound(10.0, min(zx, zy), 17.0);
        cLon += 180.0 / (256 * pow(2, zoom) / 360);    // shift city left of the panel
        update();
    }

    // Signals = messages this widget sends to main.cpp:
    //   changed()      -> requests changed, refresh the lists/stats
    //   routePlanned() -> a route was planned, show km + ETA
    //   resized()      -> window resized, reposition the floating cards
signals:
    // changed signal: tells main.cpp that requests changed, so panels refresh.
    void changed();
    // routePlanned signal: tells main.cpp the route length and stop count.
    void routePlanned(double km, int stops);
    // resized signal: tells main.cpp to reposition the floating cards.
    void resized();

protected:
    // ----- Web-Mercator maths -----
    // Converting between real-world latitude/longitude and screen pixels.
    // wx/wy give the "world pixel" position of a coordinate at a zoom level;
    // toScreen() subtracts the map centre's position to get screen pixels;
    // unproject() is the exact inverse (pixels back to lat/lon), needed for
    // dragging the map and zooming towards the mouse pointer.
    // ----- Web-Mercator maths -----
    static constexpr double PI = 3.14159265358979323846;
    // wx: converts longitude to map pixel X at a zoom level.
    static double wx(double lon, double z) { return (lon + 180) / 360 * 256 * pow(2, z); }
    // wy: converts latitude to map pixel Y at a zoom level.
    static double wy(double lat, double z) {
        double r = lat * PI / 180;
        return (1 - log(tan(r) + 1 / cos(r)) / PI) / 2 * 256 * pow(2, z);
    }
    // unproject: converts map pixels back to latitude/longitude.
    static void unproject(double X, double Y, double z, double& lat, double& lon) {
        double s = 256 * pow(2, z);
        lon = X / s * 360 - 180;
        lat = atan(sinh(PI * (1 - 2 * Y / s))) * 180 / PI;
    }
    // toScreen: converts latitude/longitude to a screen point.
    QPointF toScreen(double lat, double lon) const {
        return {wx(lon, zoom) - wx(cLon, zoom) + width() / 2.0, wy(lat, zoom) - wy(cLat, zoom) + height() / 2.0};
    }
    // toScreen: converts a place (sector/stand) to a screen point.
    QPointF toScreen(const Node& n) const { return toScreen(n.lat, n.lon); }
    // centerOn: moves the map centre to the given map pixels.
    void centerOn(double X, double Y) { unproject(X, Y, zoom, cLat, cLon); }
    // zoomAt: zooms while keeping the point under the mouse fixed.
    void zoomAt(QPointF p, double z) {
        z = qBound(10.0, z, 18.0);
        double lat, lon;
        unproject(wx(cLon, zoom) + p.x() - width() / 2.0, wy(cLat, zoom) + p.y() - height() / 2.0, zoom, lat, lon);
        zoom = z;
        centerOn(wx(lon, zoom) - (p.x() - width() / 2.0), wy(lat, zoom) - (p.y() - height() / 2.0));
        update();
    }
    // resetRoute: clears the drawn route and parks the truck.
    void resetRoute() {
        plan = City::Plan();         // empty route
        truckKm = 0;
        routeDone = false;
        nextStop = 0;
        popupNode = -1;
        emit changed();
        update();
    }

    // maxTileZoom: highest zoom level the current map style provides.
    int maxTileZoom() const { return style <= 1 ? 16 : 19; }   // Gray Canvas stops at 16
    // tileUrl: builds the download address of one map tile image.
    QString tileUrl(int z, int x, int y, int layer) const {
        auto esri = [&](const char* svc) {
            return QString("https://server.arcgisonline.com/ArcGIS/rest/services/%1/MapServer/tile/%2/%3/%4")
                .arg(svc).arg(z).arg(y).arg(x);
        };
        switch (style) {
        case 0:  return esri(layer ? "Canvas/World_Dark_Gray_Reference" : "Canvas/World_Dark_Gray_Base");
        case 1:  return esri(layer ? "Canvas/World_Light_Gray_Reference" : "Canvas/World_Light_Gray_Base");
        case 2:  return esri(layer ? "Reference/World_Boundaries_and_Places" : "World_Imagery");
        default: return layer ? QString()
                              : QString("https://tile.openstreetmap.org/%1/%2/%3.png").arg(z).arg(x).arg(y);
        }
    }
    // attribution: credit text for the current map style.
    QString attribution() const {
        switch (style) {
        case 2:  return QString::fromUtf8("Tiles © Esri — Esri, Maxar, Earthstar Geographics");
        case 3:  return QString::fromUtf8("© OpenStreetMap contributors");
        default: return QString::fromUtf8("Tiles © Esri — Esri, HERE, Garmin, © OpenStreetMap contributors");
        }
    }
    // gradeTile: recolours a map tile so it matches the dark modern UI.
    static QPixmap gradeTile(const QPixmap& pm, int gradeStyle) {
        if (gradeStyle < 0) return pm;              // labels overlay: keep crisp
        double sat, contrast, lift, tr, tg, tb;
        switch (gradeStyle) {
        case 0:  sat = 0.75; contrast = 1.10; lift = -6; tr = 0.80; tg = 0.94; tb = 1.22; break;
        case 1:  sat = 0.70; contrast = 1.04; lift =  6; tr = 0.97; tg = 1.00; tb = 1.05; break;
        case 2:  sat = 1.18; contrast = 1.06; lift =  0; tr = 1.00; tg = 1.00; tb = 1.00; break;
        default: sat = 0.30; contrast = 1.03; lift = 16; tr = 0.96; tg = 1.00; tb = 1.04; break;
        }
        QImage img = pm.toImage().convertToFormat(QImage::Format_ARGB32);
        for (int yy = 0; yy < img.height(); yy++) {
            QRgb* line = reinterpret_cast<QRgb*>(img.scanLine(yy));
            for (int xx = 0; xx < img.width(); xx++) {
                int a = qAlpha(line[xx]);
                if (a == 0) continue;
                double r = qRed(line[xx]), g = qGreen(line[xx]), b = qBlue(line[xx]);
                double gray = 0.299 * r + 0.587 * g + 0.114 * b;
                auto adj = [&](double c, double tint) {
                    c = gray + (c - gray) * sat;
                    c = (c - 128) * contrast + 128 + lift;
                    return qBound(0, int(c * tint), 255);
                };
                line[xx] = qRgba(adj(r, tr), adj(g, tg), adj(b, tb), a);
            }
        }
        return QPixmap::fromImage(img);
    }
    // fetchTile: downloads one map tile in the background and caches it.
    void fetchTile(const QString& key, const QString& url, const QString& fallbackUrl, int gradeStyle) {
        QNetworkRequest rq{QUrl(url)};
        rq.setHeader(QNetworkRequest::UserAgentHeader, "IslamabadWasteRoute/1.0 (university project)");
        rq.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::PreferCache);
        rq.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        auto* rep = net.get(rq);
        connect(rep, &QNetworkReply::finished, this, [this, rep, key, fallbackUrl, gradeStyle] {
            QPixmap pm;
            if (rep->error() == QNetworkReply::NoError) pm.loadFromData(rep->readAll());
            rep->deleteLater();
            if (pm.isNull()) {                      // provider unreachable: fall back to OSM tiles
                if (!fallbackUrl.isEmpty()) { fetchTile(key, fallbackUrl, QString(), 3); return; }
                QTimer::singleShot(8000, this, [this, key] { loading.remove(key); });
                return;
            }
            if (tiles.size() > 1200) tiles.clear();
            tiles.insert(key, gradeTile(pm, gradeStyle));
            loading.remove(key); update();
        });
    }
    // tile: returns a map tile image, from cache or by downloading it.
    QPixmap tile(int z, int x, int y, int layer = 0) {
        QString key = QString("%1/%2/%3/%4/%5").arg(style).arg(layer).arg(z).arg(x).arg(y);
        auto it = tiles.find(key);
        if (it != tiles.end()) return *it;
        QString url = tileUrl(z, x, y, layer);
        if (!url.isEmpty() && !loading.contains(key)) {
            loading.insert(key);
            QString fallback = (layer == 0 && style != 3)
                ? QString("https://tile.openstreetmap.org/%1/%2/%3.png").arg(z).arg(x).arg(y)
                : QString();
            fetchTile(key, url, fallback, layer ? -1 : style);
        }
        return QPixmap();
    }
    // showEvent: fits all sectors into view when the window first opens.
    void showEvent(QShowEvent*) override {              // fit all sectors into view once
        if (fitted) return;
        fitted = true;
        fitAll();
    }

    // label: draws a small text label with a soft background pill.
    void label(QPainter& g, QPointF p, const QString& t, bool strong) {
        QFont f = g.font(); f.setPointSize(9); f.setBold(strong); g.setFont(f);
        QFontMetrics fm(f);
        QRectF r(p.x() + 13, p.y() - 11, fm.horizontalAdvance(t) + 16, 22);
        g.setPen(Qt::NoPen);
        g.setBrush(QColor(0, 0, 0, 45)); g.drawRoundedRect(r.translated(0, 2), 11, 11);   // shadow
        g.setBrush(dark ? QColor(15, 23, 42, 225) : QColor(255, 255, 255, 235));
        g.drawRoundedRect(r, 11, 11);
        g.setPen(dark ? QColor("#f1f5f9") : QColor("#134e4a"));
        g.drawText(r, Qt::AlignCenter, t);
    }
    // truckPos: screen position of the truck along the route right now.
    QPointF truckPos() const {
        double t = truckKm;
        for (size_t i = 1; i < plan.route.size(); i++) {
            const Node &a = city.sectors[plan.route[i - 1]], &b = city.sectors[plan.route[i]];
            double w = roadKm(a, b);
            if (t <= w) { double f = w > 0 ? t / w : 0; return toScreen(a.lat + (b.lat - a.lat) * f, a.lon + (b.lon - a.lon) * f); }
            t -= w;
        }
        return toScreen(city.sectors[city.truckStand]);
    }

    // paintEvent: draws everything - tiles, roads, route, pins, truck, popup.
    void paintEvent(QPaintEvent*) override {
        QPainter g(this);
        g.setRenderHint(QPainter::Antialiasing);
        g.setRenderHint(QPainter::SmoothPixmapTransform);
        g.fillRect(rect(), style == 0 ? QColor("#111827")          // navy, same as the UI cards
                           : style == 2 ? QColor("#20241f") : QColor("#eef1f3"));

        int zi = qBound(0, (int)floor(zoom), maxTileZoom());
        double ts = 256 * pow(2, zoom - zi), cx = wx(cLon, zoom), cy = wy(cLat, zoom);
        int n = 1 << zi;
        for (int layer = 0; layer <= 1; layer++)    // base map, then labels overlay
            for (int y = (int)floor((cy - height() / 2.0) / ts); y <= (int)floor((cy + height() / 2.0) / ts); y++)
                for (int x = (int)floor((cx - width() / 2.0) / ts); x <= (int)floor((cx + width() / 2.0) / ts); x++) {
                    if (x < 0 || y < 0 || x >= n || y >= n) continue;
                    QRectF r(x * ts - cx + width() / 2.0, y * ts - cy + height() / 2.0, ts, ts);
                    QPixmap p = tile(zi, x, y, layer);
                    if (!p.isNull()) g.drawPixmap(r, p, QRectF(p.rect()));
                    else if (layer == 0) {
                        g.setPen(QColor(dark ? 255 : 0, dark ? 255 : 0, dark ? 255 : 0, 18));
                        g.setBrush(Qt::NoBrush); g.drawRect(r);
                    }
                }

        const auto& sectors = city.sectors;
        g.setPen(QPen(dark ? QColor(148, 197, 190, 80) : QColor(13, 148, 136, 70), 1.5));
        // >>> DSA TOPIC: GRAPH traversal for drawing -- every adjacency edge
        for (int from = 0; from < (int)sectors.size(); from++)
            for (auto& road : city.roads[from])
                if (from < road.neighbour)
                    g.drawLine(toScreen(sectors[from]), toScreen(sectors[road.neighbour]));

        if (plan.route.size() > 1) {                 // route: white casing, teal core, moving dashes
            QPolygonF poly;
            for (int place : plan.route) poly << toScreen(sectors[place]);
            g.setBrush(Qt::NoBrush);
            g.setPen(QPen(QColor(255, 255, 255, 230), 9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            g.drawPolyline(poly);
            g.setPen(QPen(QColor("#0d9488"), 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            g.drawPolyline(poly);
            QPen dash(QColor(255, 255, 255, 220), 2, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin);
            dash.setDashPattern({0.1, 2.2});
            dash.setDashOffset(-truckKm * 4);       // dashes flow in the truck's direction
            g.setPen(dash);
            g.drawPolyline(poly);
        }

        // >>> DSA TOPIC: LINEAR SEARCH -- has this sector been collected yet?
        auto collected = [&](int i) {               // truck already picked this sector up
            for (int k = 0; k < nextStop; k++)
                if (plan.collections[k] == i) return true;
            return false;
        };
        for (int i = 0; i < (int)sectors.size(); i++) {
            QPointF p = toScreen(sectors[i]);
            if (p.x() < -30 || p.y() < -30 || p.x() > width() + 30 || p.y() > height() + 30) continue;
            // >>> DSA TOPIC: HASH TABLE lookup -- urgency of this sector, O(1)
            int u = city.requests.get(sectors[i].name, 0);
            if (i == city.truckStand) {
                QRectF r(p.x() - 11, p.y() - 11, 22, 22);
                g.setBrush(QColor("#38bdf8")); g.setPen(QPen(Qt::white, 2)); g.drawRoundedRect(r, 7, 7);
                g.setPen(QColor("#082f49")); g.drawText(r, Qt::AlignCenter, "S");   // S = truck stand
            } else if (collected(i)) {              // done: green pin with a check
                g.setBrush(QColor("#16a34a")); g.setPen(QPen(Qt::white, 2));
                g.drawEllipse(p, 9, 9);
                QFont f = g.font(); f.setPointSize(9); f.setBold(true); g.setFont(f);
                g.setPen(Qt::white);
                g.drawText(QRectF(p.x() - 9, p.y() - 9, 18, 18), Qt::AlignCenter, QString::fromUtf8("✓"));
            } else if (u) {
                QColor c = urgencyColor(u), halo = c; halo.setAlpha(70);
                g.setPen(Qt::NoPen); g.setBrush(halo); g.drawEllipse(p, 16, 16);
                g.setBrush(c); g.setPen(QPen(Qt::white, 2)); g.drawEllipse(p, 8, 8);
            } else {                                // modern pin: white dot, teal ring, soft shadow
                double r = i == hover ? 7.5 : 5;
                g.setPen(Qt::NoPen); g.setBrush(QColor(0, 0, 0, 55));
                g.drawEllipse(p + QPointF(0, 2), r, r * 0.8);
                g.setBrush(i == hover ? QColor("#14b8a6") : QColor(Qt::white));
                g.setPen(QPen(QColor("#0d9488"), 2));
                g.drawEllipse(p, r, r);
            }
        }
        for (int i = 0; i < (int)sectors.size(); i++) {      // every sector is named on the map
            QPointF p = toScreen(sectors[i]);
            if (p.x() < -60 || p.y() < -30 || p.x() > width() + 60 || p.y() > height() + 30) continue;
            int u = city.requests.get(sectors[i].name, 0);
            QString name = QString::fromStdString(sectors[i].name);
            if (collected(i)) {                     // collected: quiet green name + check
                QFont f = g.font(); f.setPointSize(9); f.setWeight(QFont::DemiBold); g.setFont(f);
                g.setPen(dark ? QColor(0, 0, 0, 180) : QColor(255, 255, 255, 215));
                g.drawText(p + QPointF(12, 4), name + QString::fromUtf8(" ✓"));
                g.setPen(QColor("#4ade80"));
                g.drawText(p + QPointF(11, 3), name + QString::fromUtf8(" ✓"));
            }
            else if (u) label(g, p, name + "  ·  " + urgencyName(u), true);
            else if (i == hover || (i == city.truckStand && !routeDone)) label(g, p, name, i == hover);
            else {                                          // clean map label with a soft halo
                QFont f = g.font(); f.setPointSize(zoom >= 12.5 ? 9 : 8);
                f.setWeight(QFont::DemiBold); g.setFont(f);
                g.setPen(dark ? QColor(0, 0, 0, 180) : QColor(255, 255, 255, 215));
                for (QPointF o : {QPointF(7, 3), QPointF(9, 3), QPointF(8, 2), QPointF(8, 4)})
                    g.drawText(p + o, name);
                g.setPen(dark ? QColor("#f8fafc") : QColor("#1e3a3a"));
                g.drawText(p + QPointF(8, 3), name);
            }
        }
        for (size_t k = 0; k < plan.collections.size(); k++) {   // visit-order badges
            QPointF p = toScreen(sectors[plan.collections[k]]) + QPointF(-13, -13);
            g.setBrush(QColor("#0f172a")); g.setPen(QPen(Qt::white, 1.5)); g.drawEllipse(p, 9, 9);
            g.setPen(Qt::white); g.drawText(QRectF(p.x() - 9, p.y() - 9, 18, 18), Qt::AlignCenter, QString::number(k + 1));
        }
        if (plan.totalKm > 0) {                                  // animated truck
            QPointF t = truckPos();
            g.setBrush(Qt::white); g.setPen(QPen(QColor("#14b8a6"), 3)); g.drawEllipse(t, 14, 14);
            QFont f = g.font(); f.setPointSize(12); g.setFont(f);
            g.setPen(Qt::black); g.drawText(QRectF(t.x() - 14, t.y() - 14, 28, 28), Qt::AlignCenter, QString::fromUtf8("🚛"));
            if (routeDone)                          // parked at the stand, job finished
                label(g, toScreen(city.sectors[city.truckStand]), QString::fromUtf8("✓ All collected"), true);
        }
        if (popupNode >= 0) {                       // "waste collected" animation at the sector
            QPointF p = toScreen(sectors[popupNode]);
            double t = popupT;
            QColor ring("#22c55e"); ring.setAlpha(int(210 * (1 - t)));
            g.setBrush(Qt::NoBrush);
            g.setPen(QPen(ring, 1 + 3 * (1 - t)));
            g.drawEllipse(p, 10 + 30 * t, 10 + 30 * t);          // expanding pulse ring
            QString msg = QString::fromUtf8("✓ Waste collected · ")
                        + QString::fromStdString(sectors[popupNode].name);
            QFont f = g.font(); f.setPointSize(10); f.setBold(true); g.setFont(f);
            QFontMetrics fm(f);
            double fade = t < 0.15 ? t / 0.15 : (t > 0.7 ? (1 - t) / 0.3 : 1.0);
            QRectF r(p.x() - (fm.horizontalAdvance(msg) + 24) / 2, p.y() - 46 - 24 * t,
                     fm.horizontalAdvance(msg) + 24, 26);       // pill floats upward
            QColor bg("#16a34a"); bg.setAlpha(int(235 * fade));
            g.setPen(Qt::NoPen); g.setBrush(bg); g.drawRoundedRect(r, 13, 13);
            g.setPen(QColor(255, 255, 255, int(255 * fade)));
            g.drawText(r, Qt::AlignCenter, msg);
        }
        QFont f = g.font(); f.setPointSize(8); f.setBold(false); g.setFont(f);
        QString attr = attribution();
        QFontMetrics fm(f);
        QRectF ar(width() - fm.horizontalAdvance(attr) - 26, height() - 26,
                  fm.horizontalAdvance(attr) + 16, 18);
        g.setPen(Qt::NoPen); g.setBrush(QColor(dark ? 0 : 255, dark ? 0 : 255, dark ? 0 : 255, 130));
        g.drawRoundedRect(ar, 9, 9);
        g.setPen(dark ? QColor(255, 255, 255, 190) : QColor(0, 0, 0, 170));
        g.drawText(ar, Qt::AlignCenter, attr);
    }

    // >>> DSA TOPIC: LINEAR SEARCH -- nearest pin to the mouse, O(n)
    // nodeAt: returns the sector pin nearest to a mouse click, or -1.
    int nodeAt(QPoint p) const {
        int best = -1; double bd = 16;
        for (int i = 1; i < (int)city.sectors.size(); i++) {
            QPointF s = toScreen(city.sectors[i]);
            double d = hypot(s.x() - p.x(), s.y() - p.y());
            if (d < bd) { bd = d; best = i; }
        }
        return best;
    }
    // requestMenu: opens the urgency menu (Low..Critical) for a sector.
    void requestMenu(int i, QPoint globalPos) {
        QMenu m;
        QString name = QString::fromStdString(city.sectors[i].name);
        m.addAction(name + " — waste request")->setEnabled(false);
        m.addSeparator();
        for (int u = 1; u <= 5; u++) {
            auto* a = m.addAction(dot(urgencyColor(u)), QString("%1 — %2").arg(u).arg(urgencyName(u)));
            a->setData(u);
        }
        QAction* clr = nullptr;
        if (city.requests.get(city.sectors[i].name, 0)) { m.addSeparator(); clr = m.addAction("Clear request"); }
        QAction* a = m.exec(globalPos);
        if (!a) return;
        // >>> DSA TOPIC: HASH TABLE deletion / insertion from the menu choice
        if (a == clr) city.requests.erase(city.sectors[i].name);
        // (put() also updates the urgency if the sector was already pending)
        else if (a->data().isValid()) city.requests.put(city.sectors[i].name, a->data().toInt());
        else return;
        resetRoute();
    }
    // mousePressEvent: remembers where a drag or click started.
    void mousePressEvent(QMouseEvent* event) override {
        lastPos = event->pos();
        pressPos = event->pos();
        dragging = false;
    }
    // mouseMoveEvent: drags the map and highlights the hovered pin.
    void mouseMoveEvent(QMouseEvent* e) override {
        if (e->buttons() & Qt::LeftButton) {
            if ((e->pos() - pressPos).manhattanLength() > 4) dragging = true;
            if (dragging) {
                QPoint d = e->pos() - lastPos;
                centerOn(wx(cLon, zoom) - d.x(), wy(cLat, zoom) - d.y());
                update();
            }
            lastPos = e->pos();
        } else {
            int h = nodeAt(e->pos());
            if (h != hover) { hover = h; setCursor(h > 0 ? Qt::PointingHandCursor : Qt::ArrowCursor); update(); }
        }
    }
    // mouseReleaseEvent: a click (not a drag) on a pin opens its menu.
    void mouseReleaseEvent(QMouseEvent* e) override {
        if (!dragging && e->button() == Qt::LeftButton) {
            int i = nodeAt(e->pos());
            if (i > 0) requestMenu(i, mapToGlobal(e->pos()));
        }
    }
    // mouseDoubleClickEvent: double-click zooms the map in.
    void mouseDoubleClickEvent(QMouseEvent* event) override {
        zoomAt(event->pos(), zoom + 1);
    }
    // wheelEvent: mouse wheel zooms the map in and out.
    void wheelEvent(QWheelEvent* event) override {
        zoomAt(event->position(), zoom + event->angleDelta().y() / 240.0);
    }
    // resizeEvent: tells main.cpp the window size changed.
    void resizeEvent(QResizeEvent*) override {
        emit resized();   // main.cpp repositions the floating cards
    }

    // ----- Things this class remembers -----
    // tiles / loading : map pictures we have / are downloading
    // timer           : ticks every 40 ms to move the truck
    // zoom, cLat/cLon : how zoomed-in we are, and the map centre
    // truckKm         : how many km the truck has driven so far
    // routeDone       : true when truck is back at the stand (parked)
    // nextStop        : next sector still waiting to be collected
    // popupNode/T     : which sector shows "Waste collected", and
    //                   how far that small animation has reached
private:
    QNetworkAccessManager net;
    QHash<QString, QPixmap> tiles;
    QSet<QString> loading;
    QTimer timer;
    double zoom = 13.0, cLat = 0, cLon = 0, truckKm = 0;
    bool dark = true, dragging = false, fitted = false, routeDone = false;   // default: Dark
    int hover = -1, style = 0, nextStop = 0, popupNode = -1;
    double popupT = 1;   // 0..1 progress of the collection popup animation
    QPoint lastPos, pressPos;
};
