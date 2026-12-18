#include "mapscope.h"

#include <QDir>
#include <QFile>
#include <QKeyEvent>
#include <QPainter>
#include <QWheelEvent>
#include <cmath>

#include "winglet-ui/theme.h"
#include "wingletgui.h"

namespace WingletUI {

MapScope::MapScope(QWidget* parent) : QWidget{parent} {
  // Load the last latitude/longitude readings in
  currentGPS = GPSReading(WingletGUI::inst->settings.lastLatitude(), WingletGUI::inst->settings.lastLongitude(), false);
  previousGPS = GPSReading(WingletGUI::inst->settings.lastLatitude(), WingletGUI::inst->settings.lastLongitude(), false);

  setSdCardMaps(WingletGUI::inst->settings.sdCardMaps());

  setGeometry(0, 0, SCOPE_SIZE, SCOPE_SIZE);
  pixMap = QPixmap(SCOPE_SIZE, SCOPE_SIZE);
  updateMap(true);

  // --- Initialize the Debounce Timer ---
  zoomDebounceTimer = new QTimer(this);
  zoomDebounceTimer->setSingleShot(true);  // Ensures it fires only once per start()
  zoomDebounceTimer->setInterval(150);     // 150 ms debounce interval (adjust as needed)

  // Connect the timer's timeout signal to our debounced processing slot
  connect(zoomDebounceTimer, &QTimer::timeout, this, &MapScope::processDebouncedZoom);

  QTimer* tir = new QTimer(this);
  tir->start(UPDATE_INTERVAL);
  // get aircraft struct from getData()
  connect(tir, &QTimer::timeout, this, &MapScope::getAirTraffic);

  QFile fileP("/mnt/sd/airplane.svg");
  if (fileP.exists()) {
    // if it exists then replace the image with the SD card one
    DEFAULT_AIRPLANE_IMAGE = "/mnt/sd/airplane.svg";
  }

  // QHash items have to be inserted in the main method for some reason... fails when moved to the header file.
  AIRLINE_COLORS = {
      {QStringLiteral("SWA"), QColor(255, 165, 0)}, {QStringLiteral("DAL"), QColor(0, 0, 255)}, {QStringLiteral("UPS"), QColor(139, 69, 19)},
      {QStringLiteral("UAL"), QColor(0, 0, 255)},   {QStringLiteral("AAL"), QColor(255, 0, 0)}, {QStringLiteral("FDX"), QColor(162, 25, 255)},
  };

  getAirTraffic();
}

MapScope::~MapScope() { WingletGUI::inst->ledControl->clearRing(); }

void MapScope::wheelEvent(QWheelEvent* wheelEvent) {
  if (!this->viewMap) {
    if (wheelEvent->angleDelta().y() > 0) {
      if (this->pixel_to_miles + 1.0 < MAX_RADAR_ZOOM) {
        this->pixel_to_miles += 1.0f;
      }
    } else if (wheelEvent->angleDelta().y() < 0) {
      if (this->pixel_to_miles - 1.0 > MIN_RADAR_ZOOM) {
        this->pixel_to_miles -= 1.0f;
      }
    }
  } else {
    // Determine the desired zoom direction
    if (wheelEvent->angleDelta().y() > 0) {
      // Zoom In (scroll up)
      pendingZoomDirection = mapLevel < MAX_MAP_OVERZOOM ? 1 : 0;
    } else if (wheelEvent->angleDelta().y() < 0) {
      // Zoom Out (scroll down)
      pendingZoomDirection = mapLevel > MIN_MAP_ZOOM ? -1 : 0;
    } else {
      // No vertical scroll
      pendingZoomDirection = 0;
    }

    // Only start the timer if there's a pending zoom action
    if (pendingZoomDirection != 0) {
      // Start or restart the debounce timer.
      // If the user scrolls again before 150ms, the timer will reset,
      // delaying the `processDebouncedZoom` call.
      zoomDebounceTimer->start();
    }

    // IMPORTANT: Call the base class implementation.
    // This is necessary if QWidget or its parents need to handle the event too.
    QWidget::wheelEvent(wheelEvent);
  }
}

void MapScope::keyPressEvent(QKeyEvent* ev) {
  if (pressedKeys.size() >= 4) {
    pressedKeys.removeAt(0);
  }
  pressedKeys += ev->key();
  // key Combo to change map location to SD card
  if (pressedKeys.at(0) == Qt::Key_Up && pressedKeys.at(1) == Qt::Key_Up && pressedKeys.at(2) == Qt::Key_Up && pressedKeys.at(3) == Qt::Key_Right) {
    setSdCardMaps(!sdMap);
  }
  // key Combo to enable plane images
  if (pressedKeys.at(0) == Qt::Key_Up && pressedKeys.at(1) == Qt::Key_Down && pressedKeys.at(2) == Qt::Key_Left && pressedKeys.at(3) == Qt::Key_Right) {
    RENDER_AIRPLANE_IMAGE = !RENDER_AIRPLANE_IMAGE;
  }

  switch (ev->key()) {
    case Qt::Key_Up:
      if (cursorEn && this->cursorY > 50 && this->cursorY <= 430) {
        this->cursorY -= 5;
        update();
      }
      break;
    case Qt::Key_Down:
      if (cursorEn && this->cursorY >= 50 && this->cursorY < 430) {
        this->cursorY += 5;
        update();
      }
      break;
    case Qt::Key_Right:
      if (cursorEn && this->cursorX >= 50 && this->cursorX < 430) {
        this->cursorX += 5;
        update();
      }
      break;
    case Qt::Key_Left:
      if (cursorEn && this->cursorX > 50 && this->cursorX <= 430) {
        this->cursorX -= 5;
        update();
      }
      break;

    case Qt::Key_Return:
      cursorEn = !cursorEn;
      update();
      break;
    case Qt::Key_A:
      infoEn = !infoEn;
      update();
      break;
    default:
      ev->ignore();
      break;
  }
}

// whenever an update() is called this is executed
void MapScope::paintEvent(QPaintEvent* pEvent) {
  (void)pEvent;

  QPainter painter(this);
  painter.fillRect(rect(), activeTheme->palette.color(QPalette::Window));

  updateMap(false);
  if (haveMapTiles) {
    painter.drawPixmap(0, 0, pixMap);
  } else {
    painter.drawImage(115, 115, QImage(QStringLiteral(":/images/NOMAP.jpg")));
  }
  // Show what zoom level you are
  QFont bold(activeTheme->standardFont, 12);  // or Fantasy or AnyStyle or Helvetica
  painter.setFont(bold);
  painter.setPen(Qt::darkRed);
  painter.drawText(QRect(200, 450, 200, 200), 1, QStringLiteral("Zoom Level: %1").arg(this->mapLevel));
  if (sdMap) {
    if (!sdMapDir) {
      painter.drawImage(60, 60, QImage(QStringLiteral(":/images/NOSDMAP.jpg")));
      haveMapTiles = false;
    }
    painter.drawText(QRect(200, 430, 100, 100), 1, QStringLiteral("SD Maps"));
  }

  // draw Plane in the painting x, y, color
  bool infoAvailable = (infoEn && cursorEn);
  for (auto& entry : airSpace) {
    if (entry.latValid && entry.lonValid) {
      // Compute positioning on screen
      const int start_y = int(240 - entry.distance * this->pixel_to_miles);
      const QPoint coord = rotate_matrix(240, start_y, 0, 0, entry.bearing);

      // Check if extra info needs to be shown
      bool showInfo = false;
      if (infoAvailable && abs(cursorX - coord.x()) < 10 && abs(cursorY - coord.y()) < 10) {
        showInfo = true;
        infoAvailable = false;
      }

      // Draw the plane
      drawPlane(&painter, coord, &entry, showInfo);
    }
  }

  // draw cursor
  if (cursorEn) {
    QColor cursorColor = *activeTheme->radar_sweep_cursor_color_inv;
    QPen cursorPen(cursorColor);
    cursorPen.setWidth(2);
    painter.setPen(cursorPen);
    QColor cursorCenter(0, 133, 0, 0);
    painter.setBrush(cursorCenter);
    painter.drawEllipse(this->cursorX - 10, this->cursorY - 10, 20, 20);
    painter.drawLine(this->cursorX, this->cursorY - 10, this->cursorX, this->cursorY - 20);
    painter.drawLine(this->cursorX, this->cursorY + 10, this->cursorX, this->cursorY + 20);
    painter.drawLine(this->cursorX - 20, this->cursorY, this->cursorX - 10, this->cursorY);
    painter.drawLine(this->cursorX + 10, this->cursorY, this->cursorX + 20, this->cursorY);
  }

  // If information is attempting to be displayed render an "i" at the top
  if (infoEn) {
    QFont bold1(activeTheme->titleFont, 18);  // or Fantasy or AnyStyle or Helvetica
    bold1.setBold(true);
    painter.setFont(bold1);
    painter.setPen(QPen(Qt::yellow));
    painter.drawText(235, 30, QStringLiteral("I"));
  }
}

QPoint MapScope::rotate_matrix(double x, double y, double x_shift, double y_shift, double angle) {
  if (x_shift == 0) {
    x_shift = 240;
  }
  if (y_shift == 0) {
    y_shift = 240;
  }

  x = x - x_shift;
  y = y - y_shift;

  const double radians = angle * (M_PI / 180);
  const double s = sin(radians);
  const double c = cos(radians);

  QPoint tmp;

  tmp.setX((x * c) - (y * s) + x_shift);
  tmp.setY((x * s) + (y * c) + y_shift);

  return tmp;
}

// draw plane in given location x,y and color
void MapScope::drawPlane(QPainter* paint, QPoint coord, Aircraft* entry, bool showInfo) {
  if (!entry->latValid || !entry->lonValid) {
    return;
  }

  if (RENDER_AIRPLANE_IMAGE && entry->planeTrackValid) {
    QImage planeImage = QImage(DEFAULT_AIRPLANE_IMAGE);
    planeImage = planeImage.scaled(PLANE_ICON_SIZE, PLANE_ICON_SIZE, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QTransform transform;
    transform.rotate(entry->planeTrack);
    planeImage = planeImage.transformed(transform);
    paint->drawImage(QPoint(coord.x() - 8, coord.y() - 8), planeImage);
  } else {
    QColor color = DEFAULT_AIRPLANE;

    if (entry->callSignValid && entry->callSign.size() >= 3) {
      auto it = AIRLINE_COLORS.constFind(entry->callSign.left(3));
      if (it != AIRLINE_COLORS.constEnd()) {
        color = it.value();
      }
    }

    if (entry->onGroundValid && entry->isOnGround) {
      color = AIRPLANE_ON_GROUND_COLOR;
    }
    paint->setBrush(QBrush(color));
    paint->setPen(QPen(color));

    paint->drawEllipse(coord.x() - AIRCRAFT_OFFSET, coord.y() - AIRCRAFT_OFFSET, AIRCRAFT_SIZE, AIRCRAFT_SIZE);
  }

  // If the cursor is hovering over this plane then render the details of it.
  if (showInfo) {
    QFont bold(activeTheme->standardFont, 10);  // or Fantasy or AnyStyle or Helvetica
    paint->setFont(bold);
    if (entry->callSignValid) {
      paint->drawText(coord.x() - 40, coord.y() - 30, entry->callSign);
    } else {
      paint->drawText(coord.x() - 40, coord.y() - 30, QString::number(entry->icao24, 16).rightJustified(6, '0').toUpper());
    }
    paint->drawText(coord.x() - 40, coord.y() - 20, QString::number(entry->distance, 'f', 2) + QStringLiteral("nm"));
  }
}

// calls get data to return aircraft struct
void MapScope::getAirTraffic() {
  airSpace = WingletGUI::inst->adsbReceiver->airspace();
  auto reading = WingletGUI::inst->gpsReceiver->lastReading();
  if (reading.valid) {
    currentGPS = reading;
  }
  update();
}

// if true then force an update by other means than the paint event
// paint event set to false to check if GPS changed or image NULL
bool MapScope::updateMap(bool doForce) {
  const int diff_lat = abs((currentGPS.latitude * 1000) - (previousGPS.latitude * 1000));
  const int diff_lon = abs((currentGPS.longitude * 1000) - (previousGPS.longitude * 1000));

  if (doForce || diff_lat > 0 || diff_lon > 0) {
    const bool status = setMapTile(this->mapLevel, currentGPS.latitude, currentGPS.longitude);
    haveMapTiles = status;
    if (status) {
      previousGPS = currentGPS;
    }
    return status;
  }

  return false;
}

bool MapScope::setMapTile(int zoom, double lat, double lon) {
  QMutexLocker locker(&state_mutex);

  const int zo = zoom > MAX_MAP_ZOOM ? MAX_MAP_ZOOM : zoom;
  const int overZoom = zo == MAX_MAP_ZOOM ? zoom - MAX_MAP_ZOOM : 0;
  const double n = pow(2.0, zo);
  const double lat_rad = lat * M_PI / 180.0;

  const double x = (lon + 180.0) / 360.0 * n;
  const double y = (1.0 - asinh(tan(lat_rad)) / M_PI) / 2.0 * n;

  const double pixOfImage = 512 << overZoom;
  const double correction = pixOfImage - 240;  // 240 = 256 - 16

  double intX = 0.0;
  double intY = 0.0;
  const double fractionX = modf(x, &intX);
  const double fractionY = modf(y, &intY);

  const int ix = static_cast<int>(intX);
  const int iy = static_cast<int>(intY);

  const double x_shift = pixOfImage - fractionX * pixOfImage - correction;
  const double y_shift = (-1.0 * fractionY * pixOfImage) - correction;

  if (sdMap) {
    QDir mapsDir(SD_MAP_FILES);
    sdMapDir = mapsDir.exists();
    if (!sdMapDir) {
      return false;
    }
    mapLocation = SD_MAP_FILES;
  } else {
    mapLocation = LOCAL_MAP_FILES;
  }

  QPainter p(&pixMap);
  p.setCompositionMode(QPainter::CompositionMode_Source);
  p.fillRect(pixMap.rect(), Qt::transparent);

  QByteArray formatLatin1 = QString::number(zoom).toLatin1();
  if (zoom > MAX_MAP_ZOOM) {
    formatLatin1 += ";" + QString::number(overZoom).toLatin1();
  }
  const QString baseDir = mapLocation + QStringLiteral("/%1").arg(zo);

  auto drawSingleTile = [&](int dx, int dy, double posX, double posY) -> bool {
    const QString path = baseDir + QStringLiteral("/%1/%2.pbf").arg(ix + dx).arg(iy + dy);
    QImage tile(path, formatLatin1.constData());
    if (tile.isNull()) {
      return false;
    }
    p.drawImage(QRectF(posX, posY, pixOfImage, pixOfImage), tile);
    return true;
  };

  // Only load and draw visible tiles
  const bool drawLeftCol = (x_shift > 0.0);
  const bool drawRightCol = (x_shift + pixOfImage < SCOPE_SIZE);
  const bool drawTopRow = (y_shift + pixOfImage > 0.0);
  const bool drawBotRow = (y_shift + pixOfImage * 2.0 < SCOPE_SIZE);

  if (drawTopRow) {
    if (drawLeftCol && !drawSingleTile(-1, -1, -pixOfImage + x_shift, y_shift)) {
      return false;
    }
    if (!drawSingleTile(0, -1, x_shift, y_shift)) {
      return false;
    }
    if (drawRightCol && !drawSingleTile(1, -1, pixOfImage + x_shift, y_shift)) {
      return false;
    }
  }

  if (drawLeftCol && !drawSingleTile(-1, 0, -pixOfImage + x_shift, pixOfImage + y_shift)) {
    return false;
  }
  if (!drawSingleTile(0, 0, x_shift, pixOfImage + y_shift)) {
    return false;
  }
  if (drawRightCol && !drawSingleTile(1, 0, pixOfImage + x_shift, pixOfImage + y_shift)) {
    return false;
  }

  if (drawBotRow) {
    if (drawLeftCol && !drawSingleTile(-1, 1, -pixOfImage + x_shift, pixOfImage * 2.0 + y_shift)) {
      return false;
    }
    if (!drawSingleTile(0, 1, x_shift, pixOfImage * 2.0 + y_shift)) {
      return false;
    }
    if (drawRightCol && !drawSingleTile(1, 1, pixOfImage + x_shift, pixOfImage * 2.0 + y_shift)) {
      return false;
    }
  }

  return true;
}

void MapScope::processDebouncedZoom() {
  // Reset the pending zoom direction immediately, as we are now processing it
  const int currentZoomDirection = pendingZoomDirection;
  pendingZoomDirection = 0;

  if (currentZoomDirection != 0) {
    this->mapLevel += currentZoomDirection;
    this->pixel_to_miles = mapValue[mapLevel] / cos(currentGPS.latitude * M_PI / 180);
    updateMap(true);
    update();
  }
}

void MapScope::setSdCardMaps(bool val) {
  sdMap = val;
  if (sdMap) {
    QDir mapsDir(SD_MAP_FILES);
    sdMapDir = mapsDir.exists();
  } else {
    sdMapDir = false;
  }
}

}  // namespace WingletUI
