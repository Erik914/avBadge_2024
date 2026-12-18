#ifndef WINGLETUI_MAPSCOPE_H
#define WINGLETUI_MAPSCOPE_H

#include <QMutex>
#include <QTimer>
#include <QWidget>

#include "winglet-ui/worker/adsbreceiver.h"
#include "winglet-ui/worker/gpsreceiver.h"

namespace WingletUI {

class MapScope : public QWidget {
  Q_OBJECT
 public:
  explicit MapScope(QWidget* parent = nullptr);
  ~MapScope();

  static constexpr int MIN_RADAR_ZOOM = 1;
  static constexpr int MAX_RADAR_ZOOM = 40;
  static constexpr int MIN_MAP_ZOOM = 7;
  static constexpr int MAX_MAP_ZOOM = 14;
  static constexpr int MAX_MAP_OVERZOOM = 17;

  static constexpr int UPDATE_INTERVAL = 100;

  static constexpr int AIRCRAFT_SIZE = 5;  // In Pixels
  static constexpr int AIRCRAFT_OFFSET =
      2;  // In Pixels, want to offset this amount to render the aircraft center. If AIRCRAFT_SIZE == 1 then offset would = 0, otherwise half rounded down

  static constexpr int SCOPE_SIZE = 480;
  static constexpr int PLANE_ICON_SIZE = 20;

  const QString LOCAL_MAP_FILES = QStringLiteral("/opt/winglet-gui/maps/");
  const QString SD_MAP_FILES = QStringLiteral("/mnt/sd/maps/");
  QString mapLocation = SD_MAP_FILES;

  static constexpr int MAX_RANGE_MILES = 55;
  float pixel_to_miles = (480.0 / (MAX_RANGE_MILES * 2));  // The beginning
  // std::map<int,int> mapValue =
  // {{7,1.315898609975},{8,2.631814435417},{9,5.263628870835},{10,10.527257741670},{11,21.054515483339},{12,42.108480075355},{13,84.219163744832}};
  // Below measured in nautical miles. Above is measured in miles.
  // 1852*pixOfImage*2^(zoom)/40075016.686
  // std::map<int, int> mapValue = {{7, 1.51430907604252},   {8, 3.02863796329003},   {9, 6.05727592658006},   {10, 12.11455185316010},
  //                                {11, 24.22910370632020}, {12, 48.45757345822760}, {13, 96.91768276728240}, {14, 193.832757922},
  //                                {15, 387.665515843},     {16, 775.331031686},     {17, 1550.66206337}};  // for pixOfImage = 256
  std::map<int, int> mapValue = {
      {7, 3.02863684252},  {8, 6.05727368505},  {9, 12.1145473701},  {10, 24.2290947402}, {11, 48.4581894804}, {12, 96.9163789608},
      {13, 193.832757922}, {14, 387.665515843}, {15, 775.331031686}, {16, 1550.66206337}, {17, 3101.32412674}};  // for pixOfImage = 512

  int mapLevel = 7;

  QList<int> pressedKeys = {0, 0, 0, 0};
  // cursor setup
  bool cursorEn = false;
  bool infoEn = false;
  int cursorX = 240;
  int cursorY = 240;
  bool viewMap = true;
  bool haveMapTiles = true;
  bool sdMap = false;
  bool sdMapDir = false;
  QMap<quint32, Aircraft> airSpace;
  GPSReading currentGPS;
  GPSReading previousGPS;
  int pendingZoomDirection = 0;

  /*
   * User configurable variables to set color and icon preferences.
   */
  QColor DEFAULT_AIRPLANE = QColor(255, 0, 255);
  QColor AIRPLANE_ON_GROUND_COLOR = QColor(128, 128, 128);
  QHash<QString, QColor> AIRLINE_COLORS;

  bool RENDER_AIRPLANE_IMAGE = false;
  QString DEFAULT_AIRPLANE_IMAGE = QStringLiteral(":/images/airplane.svg");

  void drawPlane(QPainter* paint, QPoint coord, Aircraft* entry, bool showInfo);

  QPoint rotate_matrix(double x, double y, double x_shift, double y_shift, double angle);

  bool setMapTile(int zoom, double lat, double lon);

  bool updateMap(bool doForce);
  QPixmap pixMap;
  void setSdCardMaps(bool val);

 protected:
  void paintEvent(QPaintEvent* pEvent) override;
  void wheelEvent(QWheelEvent* ev) override;
  void keyPressEvent(QKeyEvent* ev) override;
  QTimer* zoomDebounceTimer;

 private slots:
  void getAirTraffic();
  void processDebouncedZoom();

 private:
  QMutex state_mutex;
};

}  // namespace WingletUI

#endif  // WINGLETUI_MapScope_H
