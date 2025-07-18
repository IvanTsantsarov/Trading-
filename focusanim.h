#ifndef FOCUSANIM_H
#define FOCUSANIM_H

#include <QDialog>

class QPropertyAnimation;

namespace Ui {
class FocusAnim;
}

class FocusAnim : public QDialog
{
    Q_OBJECT

public:
    explicit FocusAnim(QWidget *parent = nullptr);
    ~FocusAnim();

    void start(QWidget* target);
    void stop();

protected:
protected:
    void paintEvent(QPaintEvent *) override;

private:
    Ui::FocusAnim *ui;
    QPropertyAnimation *mAnim = NULL;

};

#endif // FOCUSANIM_H
