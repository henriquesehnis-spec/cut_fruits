#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QList>
#include <QPoint>

// 定义水果的数据结构
struct Fruit {
    double x, y;
    double vx, vy;
    int type; // 0: 普通, 1: 金苹果, 2: 炸弹
    bool isCut;
    int radius;
    QColor color;
};

class GameWidget : public QWidget {
    Q_OBJECT

public:
    GameWidget(QWidget *parent = nullptr);

protected:
    // 核心重写事件
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void updateGame();  // 物理引擎主循环
    void spawnFruits(); // 生成水果

private:
    void checkCollision(const QPoint &pos);
    void restartGame();

    QTimer *gameTimer;
    QTimer *spawnTimer;

    QList<Fruit> fruits;
    QList<QPoint> trail; // 刀光轨迹

    int score;
    int lives;
    bool gameOver;
    int bombFlashCounter; // 用于炸弹闪烁动画
};

#endif // GAMEWIDGET_H