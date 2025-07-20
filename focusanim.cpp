#include <QPropertyAnimation>
#include <QPainter>
#include "focusanim.h"
#include "ui_focusanim.h"


#define FOCUS_ANIM_DURATION 1000
#define FOCUS_ANIM_LOOPS 2
#define FOCUS_RECT_TICKNESS 5
#define FOCUS_RECT_COLOR QColor(0, 0, 200, 160)
#define FOCUS_ANIM_GROW QPoint(20, 20)

FocusAnim::FocusAnim(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::FocusAnim)
{
    ui->setupUi(this);

    setWindowFlags( Qt::Tool | Qt::FramelessWindowHint );
    setAttribute(Qt::WA_TranslucentBackground);
}

FocusAnim::~FocusAnim()
{
    delete ui;
}

void FocusAnim::start(QWidget *target)
{
    raise();
    show();

    mTarget = target;

    QRect r = target->rect();
    QPoint p1 = target->mapToGlobal( r.topLeft() );
    QPoint p2 = target->mapToGlobal( r.bottomRight() );

    if( mAnim ) {
        delete mAnim;
    }

    mAnim = new QPropertyAnimation( this ,"geometry" );
    mAnim->setStartValue( QRect(p1, p2) );
    mAnim->setEndValue( QRect( p1 - FOCUS_ANIM_GROW,  p2 + FOCUS_ANIM_GROW) );
    mAnim->setEasingCurve(QEasingCurve::OutBounce);
    mAnim->setDuration( FOCUS_ANIM_DURATION );
    mAnim->setLoopCount( FOCUS_ANIM_LOOPS );
    mAnim->start();

    mIsPlaying = true;

    connect( mAnim, &QPropertyAnimation::finished, this, [this](){ mIsPlaying = false; hide(); } );
}


void FocusAnim::stop()
{
    if( mAnim) {
        mAnim->stop();
    }

    hide();
}

void FocusAnim::refresh()
{
    if( !mIsPlaying ) {
        return;
    }

}

void FocusAnim::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Draw semi-transparent outer rectangle

    p.setBrush(FOCUS_RECT_COLOR);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(rect(), 10, 10 );

    // Cut out inner transparent hole
    QRegion outer(rect());
    QRegion inner(rect().adjusted(FOCUS_RECT_TICKNESS, FOCUS_RECT_TICKNESS, -FOCUS_RECT_TICKNESS, -FOCUS_RECT_TICKNESS), QRegion::Rectangle);
    QRegion hollow = outer.subtracted(inner);
    setMask(hollow);
}

