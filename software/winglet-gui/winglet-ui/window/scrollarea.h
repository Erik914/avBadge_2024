#ifndef SCROLLAREA_H
#define SCROLLAREA_H

#include <QDebug>
#include <QKeyEvent>
#include <QScrollArea>
#include <QWheelEvent>
#include <QWidget>

#include "winglet-ui/widget/statusbar.h"
#include "winglet-ui/window/flightboard.h"

namespace WingletUI {

class ScrollArea : public QWidget {
  Q_OBJECT

 private:
  FlightBoard* flightBoard;
  StatusBar* statusBar;
  QScrollArea* scrollArea;
  QLabel* titleLabel;
  QLabel* avLogoLabel;

 public:
  explicit ScrollArea(QWidget* parent = nullptr);

  ~ScrollArea();

 protected:
  void wheelEvent(QWheelEvent* event);
  void keyPressEvent(QKeyEvent* ev) override;
  void scrollWithDegrees(const QPoint& degrees);
  void setLeds();
};

}  // namespace WingletUI

#endif  // SCROLLAREA_H
