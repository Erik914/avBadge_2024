#ifndef WINGLETUI_GPSBOARD_H
#define WINGLETUI_GPSBOARD_H

#include <QKeyEvent>
#include <QLabel>
#include <QPalette>
#include <QTableWidget>
#include <QWheelEvent>
#include <QWidget>

#include "winglet-ui/hardware/ledcontrol.h"
#include "winglet-ui/widget/statusbar.h"
#include "winglet-ui/worker/gpsreceiver.h"

namespace WingletUI {

class GPSBoard : public QWidget {
  Q_OBJECT
 public:
  explicit GPSBoard(QWidget* parent = nullptr);
  ~GPSBoard();

 protected:
  // void paintEvent(QPaintEvent *pEvent) override;
  void wheelEvent(QWheelEvent* event) override;
  void keyPressEvent(QKeyEvent* ev) override;

 private slots:
  void getGPS();

 private:
  QLabel* avLogoLabel;
  GPSReading currentGPS;
  QMap<quint32, Satellite> ephemeris;
  GPSConstellation constellation;

  QTableWidget* tableWidget;
  QFont tableFont;
  QPalette palette;

  QLabel* titleLabel;
  StatusBar* statusBar;

  bool doSort = false;
  bool sortDesc = true;
  int col_index_sorting = 0;

  QTableWidgetItem* latItem;
  QTableWidgetItem* lonItem;
  QTableWidgetItem* mslItem;
  QTableWidgetItem* velItem;
  QTableWidgetItem* pdopItem;
  QTableWidgetItem* hdopItem;
  QTableWidgetItem* vdopItem;
  QTableWidgetItem* zuluItem;
  QTableWidget* mainTable;

  QLabel* posStatusLabel;
  QLabel* satelliteLabel;
};

}  // namespace WingletUI

#endif  // WINGLETUI_GPSBOARD_H
