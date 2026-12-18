#ifndef WINGLETUI_GPSTRACKER_H
#define WINGLETUI_GPSTRACKER_H

#include <QLabel>
#include <QWidget>

#include "winglet-ui/worker/gpsreceiver.h"

#define PIXEL_SIZE 10  // In Pixels
#define PIXEL_OFFSET \
  5  // In Pixels, want to offset this amount to render the aircraft center. If PIXEL_OFFSET == 1 then offset would = 0, otherwise half rounded down

namespace WingletUI {

class GPSTracker : public QWidget {
  Q_OBJECT
 public:
  explicit GPSTracker(QWidget* parent = nullptr);
  ~GPSTracker();

  bool infoStatus = false;

  // cursor setup
  bool cursorEn = false;
  bool infoEn = false;
  int cursorX = 240;
  int cursorY = 240;
  QMap<quint32, Satellite> ephemeris;

  /*
   * User configurable variables to set color and icon preferences.
   */
  QColor DEFAULT_SATELLITE = QColor(255, 0, 255);

  void drawSat(QPainter* paint, QPoint coord, Satellite* entry);
  void drawInfoBox(QPainter* paint, QPoint coord, Satellite* entry);

  void drawCircle(QPainter* paint, int val);

 protected:
  void paintEvent(QPaintEvent* pEvent) override;
  void keyPressEvent(QKeyEvent* ev) override;

 private slots:
  void getEphemeris();

 private:
  QLabel* label;
  QRect tempInfoBox;
};

}  // namespace WingletUI

#endif  // WINGLETUI_GPSTRACKER_H
