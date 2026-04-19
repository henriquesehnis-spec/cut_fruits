#include "gamewidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QRandomGenerator>
#include <QPainterPath>
#include <cmath>

GameWidget::GameWidget(QWidget *parent)
    : QWidget(parent), score(0), lives(3), gameOver(false), bombFlashCounter(0)
{
    // 设置窗口属性
    setWindowTitle("切水果 - 纯 C++ 硬核版");
    setFixedSize(800, 600);

    // 初始化物理与渲染定时器 (约 60 FPS)
    gameTimer = new QTimer(this);
    connect(gameTimer, &QTimer::timeout, this, &GameWidget::updateGame);
    gameTimer->start(16);

    // 初始化水果生成定时器
    spawnTimer = new QTimer(this);
    connect(spawnTimer, &QTimer::timeout, this, &GameWidget::spawnFruits);
    spawnTimer->start(1500);
}

void GameWidget::spawnFruits() {
    if (gameOver) return;

    int count = QRandomGenerator::global()->bounded(1, 4); // 每次随机 1 到 3 个
    for (int i = 0; i < count; ++i) {
        Fruit f;
        f.radius = 40;
        f.x = QRandomGenerator::global()->bounded(50, width() - 100);
        f.y = height() + 50;

        // 随机初速度
        f.vx = (QRandomGenerator::global()->generateDouble() - 0.5) * 14;
        f.vy = -16 - QRandomGenerator::global()->generateDouble() * 8;
        f.isCut = false;

        // 决定类型：80%普通，10%稀有，10%炸弹
        double randType = QRandomGenerator::global()->generateDouble();
        if (randType > 0.9) {
            f.type = 2; // 炸弹
            f.radius = 35;
            f.color = QColor(28, 28, 30);
        } else if (randType > 0.8) {
            f.type = 1; // 金苹果
            f.color = QColor(255, 204, 0);
        } else {
            f.type = 0; // 普通水果
            QList<QColor> colors = {QColor(255, 59, 48), QColor(76, 217, 100), QColor(0, 122, 255)};
            f.color = colors[QRandomGenerator::global()->bounded(3)];
        }
        fruits.append(f);
    }

    // 根据分数增加难度
    int newInterval = std::max(400, 1500 - score * 2);
    spawnTimer->setInterval(newInterval);
}

void GameWidget::updateGame() {
    bombFlashCounter++;

    // 处理轨迹消散
    if (!trail.isEmpty()) {
        trail.removeFirst();
    }

    // 更新水果物理运动
    for (int i = fruits.size() - 1; i >= 0; --i) {
        fruits[i].x += fruits[i].vx;
        fruits[i].y += fruits[i].vy;
        fruits[i].vy += 0.45; // 重力加速度

        // 如果掉出屏幕底部
        if (fruits[i].y > height() + 100) {
            if (!fruits[i].isCut && fruits[i].type != 2 && !gameOver) {
                lives--; // 漏掉普通/金水果扣血
                if (lives <= 0) gameOver = true;
            }
            fruits.removeAt(i);
        }
    }

    update(); // 触发界面的重绘 paintEvent
}

void GameWidget::checkCollision(const QPoint &pos) {
    for (int i = 0; i < fruits.size(); ++i) {
        if (!fruits[i].isCut) {
            double centerX = fruits[i].x + fruits[i].radius;
            double centerY = fruits[i].y + fruits[i].radius;
            double dx = centerX - pos.x();
            double dy = centerY - pos.y();
            double distance = std::sqrt(dx * dx + dy * dy);

            // 碰撞判定半径加上一定的“刀锋”误差
            if (distance < fruits[i].radius + 25) {
                fruits[i].isCut = true;

                if (fruits[i].type == 0) score += 10;
                else if (fruits[i].type == 1) score += 30;
                else if (fruits[i].type == 2) {
                    lives--;
                    if (lives <= 0) gameOver = true;
                }

                // 切开后的物理效果
                fruits[i].vx = fruits[i].vx > 0 ? fruits[i].vx + 8 : fruits[i].vx - 8;
                fruits[i].vy = -5;
                fruits[i].color = (fruits[i].type == 2) ? QColor(255, 59, 48) : QColor(142, 142, 147);
                fruits[i].radius /= 1.5;
            }
        }
    }
}

// ---------------- 鼠标事件处理 ----------------
void GameWidget::mousePressEvent(QMouseEvent *event) {
    if (gameOver) {
        // 如果游戏结束，点击屏幕中央重新开始
        QRect restartBtn(width() / 2 - 80, height() / 2 + 50, 160, 50);
        if (restartBtn.contains(event->pos())) {
            restartGame();
        }
        return;
    }
    trail.clear();
    trail.append(event->pos());
    checkCollision(event->pos());
}

void GameWidget::mouseMoveEvent(QMouseEvent *event) {
    if (gameOver) return;

    // 记录鼠标轨迹
    trail.append(event->pos());
    if (trail.size() > 15) {
        trail.removeFirst();
    }
    checkCollision(event->pos());
}

void GameWidget::mouseReleaseEvent(QMouseEvent *event) {
    Q_UNUSED(event);
    trail.clear();
}

void GameWidget::restartGame() {
    score = 0;
    lives = 3;
    gameOver = false;
    fruits.clear();
    trail.clear();
    spawnTimer->setInterval(1500);
}

// ---------------- 绘图引擎核心 ----------------
void GameWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing); // 开启抗锯齿

    // 1. 绘制背景
    painter.fillRect(rect(), QColor(44, 62, 80));

    // 2. 绘制所有水果
    for (const Fruit &f : fruits) {
        painter.setBrush(f.color);

        // 边框处理：炸弹闪烁红光，水果白色边框
        if (f.type == 2 && !f.isCut) {
            painter.setPen(QPen((bombFlashCounter % 15 < 7) ? QColor(255, 59, 48) : Qt::white, 4));
        } else {
            painter.setPen(QPen(Qt::white, 2));
        }

        if (f.type == 2) {
            // 炸弹画圆角矩形
            painter.drawRoundedRect(f.x, f.y, f.radius * 2, f.radius * 2, 15, 15);
        } else {
            // 水果画圆形
            painter.drawEllipse(f.x, f.y, f.radius * 2, f.radius * 2);
        }
    }

    // 3. 绘制刀光轨迹
    if (trail.size() > 1) {
        QPainterPath path;
        path.moveTo(trail.first());
        for (int i = 1; i < trail.size(); ++i) {
            path.lineTo(trail[i]);
        }
        painter.setPen(QPen(QColor(255, 255, 255, 200), 6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
    }

    // 4. 绘制 UI 状态栏
    painter.setPen(Qt::white);
    painter.setFont(QFont("Arial", 24, QFont::Bold));
    painter.drawText(20, 50, QString("分数: %1").arg(score));

    painter.setPen(QColor(255, 59, 48));
    QString hearts;
    for(int i = 0; i < lives; i++) hearts += "❤ ";
    painter.drawText(300, 50, QString("生命: %1").arg(hearts));

    // 5. 绘制 Game Over 画面
    if (gameOver) {
        painter.fillRect(rect(), QColor(0, 0, 0, 200)); // 半透明黑底

        painter.setPen(QColor(255, 59, 48));
        painter.setFont(QFont("Arial", 48, QFont::Bold));
        painter.drawText(rect(), Qt::AlignCenter, "游戏结束\n最终得分: " + QString::number(score));

        // 重新开始按钮
        QRect restartBtn(width() / 2 - 80, height() / 2 + 50, 160, 50);
        painter.setBrush(QColor(76, 217, 100));
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(restartBtn, 25, 25);

        painter.setPen(Qt::white);
        painter.setFont(QFont("Arial", 16, QFont::Bold));
        painter.drawText(restartBtn, Qt::AlignCenter, "重新开始");
    }
}