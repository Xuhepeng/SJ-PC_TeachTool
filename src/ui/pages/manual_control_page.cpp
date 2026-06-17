#include "ui/pages/manual_control_page.h"

#include <QAbstractButton>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QIcon>
#include <QList>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QToolButton>
#include <QVBoxLayout>

#include "ui/language_manager.h"

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}

class DirectionButton : public QToolButton
{
public:
    enum class Symbol
    {
        Up,
        Down,
        Left,
        Right,
        Stop,
        Home,
        RotatePositive,
        RotateNegative,
        Lock,
        Unlock,
        Process
    };

    explicit DirectionButton(Symbol symbol, QWidget *parent = nullptr)
        : QToolButton(parent),
          m_symbol(symbol)
    {
        setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        setCursor(Qt::PointingHandCursor);
        setMinimumSize(138, 112);
        setIconSize(QSize(34, 34));
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setStyleSheet(QStringLiteral(R"(
QToolButton {
    border-radius: 18px;
    border: 1px solid rgba(78, 153, 204, 0.55);
    background: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 1,
        stop: 0 rgba(17, 44, 66, 0.95),
        stop: 1 rgba(9, 24, 39, 0.98)
    );
    color: #ecf9ff;
    font-weight: 700;
    padding: 10px 8px 8px 8px;
}
QToolButton:hover {
    border-color: rgba(123, 226, 255, 0.85);
    background: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 1,
        stop: 0 rgba(23, 62, 90, 1.0),
        stop: 1 rgba(11, 34, 54, 1.0)
    );
}
QToolButton:pressed {
    background: rgba(8, 21, 34, 1.0);
    padding-top: 12px;
}
)"));
        updateIcon();
    }

    void setAccentColor(const QColor &color)
    {
        m_accent = color;
        updateIcon();
    }

private:
    static void drawArrow(QPainter &painter, const QRectF &rect, qreal angleDeg)
    {
        painter.save();
        painter.translate(rect.center());
        painter.rotate(angleDeg);

        const qreal w = rect.width();
        const qreal h = rect.height();
        QPainterPath path;
        path.moveTo(0, -h * 0.42);
        path.lineTo(w * 0.38, h * 0.02);
        path.lineTo(w * 0.16, h * 0.02);
        path.lineTo(w * 0.16, h * 0.42);
        path.lineTo(-w * 0.16, h * 0.42);
        path.lineTo(-w * 0.16, h * 0.02);
        path.lineTo(-w * 0.38, h * 0.02);
        path.closeSubpath();
        painter.drawPath(path);
        painter.restore();
    }

    static void drawHome(QPainter &painter, const QRectF &rect)
    {
        QPainterPath path;
        path.moveTo(rect.center().x(), rect.top() + rect.height() * 0.08);
        path.lineTo(rect.right() - rect.width() * 0.08, rect.center().y());
        path.lineTo(rect.right() - rect.width() * 0.22, rect.center().y());
        path.lineTo(rect.right() - rect.width() * 0.22, rect.bottom() - rect.height() * 0.10);
        path.lineTo(rect.left() + rect.width() * 0.22, rect.bottom() - rect.height() * 0.10);
        path.lineTo(rect.left() + rect.width() * 0.22, rect.center().y());
        path.lineTo(rect.left() + rect.width() * 0.08, rect.center().y());
        path.closeSubpath();
        painter.drawPath(path);
    }

    static void drawPause(QPainter &painter, const QRectF &rect)
    {
        const qreal barW = rect.width() * 0.16;
        const QRectF left(rect.center().x() - barW * 1.5, rect.top() + rect.height() * 0.12,
                          barW, rect.height() * 0.76);
        const QRectF right(rect.center().x() + barW * 0.5, rect.top() + rect.height() * 0.12,
                           barW, rect.height() * 0.76);
        painter.drawRoundedRect(left, 4, 4);
        painter.drawRoundedRect(right, 4, 4);
    }

    void drawLock(QPainter &painter, const QRectF &rect, bool unlocked) const
    {
        painter.setPen(QPen(m_accent, 4.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QRectF shackle(rect.left() + rect.width() * 0.25, rect.top() + rect.height() * 0.05,
                       rect.width() * 0.50, rect.height() * 0.52);
        if (unlocked)
        {
            shackle.translate(rect.width() * 0.12, 0);
        }
        painter.drawArc(shackle, 0, 180 * 16);
        painter.setPen(Qt::NoPen);
        painter.setBrush(m_accent);
        QRectF base(rect.left() + rect.width() * 0.18, rect.center().y() - rect.height() * 0.02,
                    rect.width() * 0.64, rect.height() * 0.38);
        painter.drawRoundedRect(base, 6, 6);
    }

    void drawRotate(QPainter &painter, const QRectF &rect, bool positive) const
    {
        painter.save();
        painter.setPen(QPen(m_accent, 5, Qt::SolidLine, Qt::RoundCap));
        QRectF arc = rect.adjusted(rect.width() * 0.15, rect.height() * 0.10,
                                   -rect.width() * 0.15, -rect.height() * 0.12);
        painter.drawArc(arc, positive ? 30 * 16 : 150 * 16, positive ? 260 * 16 : -260 * 16);
        painter.setPen(Qt::NoPen);
        painter.setBrush(m_accent);
        const QRectF arrowRect = positive
                                     ? QRectF(rect.right() - rect.width() * 0.34, rect.top(),
                                              rect.width() * 0.28, rect.height() * 0.28)
                                     : QRectF(rect.left() + rect.width() * 0.06, rect.top(),
                                              rect.width() * 0.28, rect.height() * 0.28);
        drawArrow(painter, arrowRect, positive ? 90 : -90);
        painter.restore();
    }

    void updateIcon()
    {
        QPixmap pixmap(iconSize());
        pixmap.fill(Qt::transparent);

        QPainter painter(&pixmap);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(m_accent);

        const QRectF rect(2, 2, pixmap.width() - 4, pixmap.height() - 4);
        switch (m_symbol)
        {
        case Symbol::Up:
            drawArrow(painter, rect, 0);
            break;
        case Symbol::Down:
            drawArrow(painter, rect, 180);
            break;
        case Symbol::Left:
            drawArrow(painter, rect, -90);
            break;
        case Symbol::Right:
            drawArrow(painter, rect, 90);
            break;
        case Symbol::Stop:
            painter.drawRoundedRect(rect.adjusted(rect.width() * 0.24, rect.height() * 0.18,
                                                  -rect.width() * 0.24, -rect.height() * 0.18),
                                    6, 6);
            break;
        case Symbol::Home:
            drawHome(painter, rect);
            break;
        case Symbol::RotatePositive:
            drawRotate(painter, rect, true);
            break;
        case Symbol::RotateNegative:
            drawRotate(painter, rect, false);
            break;
        case Symbol::Lock:
            drawLock(painter, rect, false);
            break;
        case Symbol::Unlock:
            drawLock(painter, rect, true);
            break;
        case Symbol::Process:
            painter.drawEllipse(rect.adjusted(rect.width() * 0.20, rect.height() * 0.12,
                                              -rect.width() * 0.20, -rect.height() * 0.12));
            break;
        }

        setIcon(QIcon(pixmap));
    }

    Symbol m_symbol = Symbol::Stop;
    QColor m_accent = QColor("#16bff0");
};

QAbstractButton *makeMotionButton(DirectionButton::Symbol symbol, QWidget *parent, const QColor &accent)
{
    auto *button = new DirectionButton(symbol, parent);
    button->setAccentColor(accent);
    return button;
}

QGroupBox *makeGroup(QWidget *parent)
{
    auto *group = new QGroupBox(parent);
    group->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    return group;
}

void syncTooltips(std::initializer_list<QAbstractButton *> buttons)
{
    for (auto *button : buttons)
    {
        button->setToolTip(button->text());
        button->setAccessibleName(button->text());
    }
}
}

ManualControlPage::ManualControlPage(QWidget *parent)
    : QWidget(parent)
{
    // 手动控制页采用“方向控制台 + 功能卡片”布局，保证按钮图标与文字稳定显示。
    auto *pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    pageLayout->addWidget(scrollArea);

    auto *contentWidget = new QWidget(scrollArea);
    auto *rootLayout = new QVBoxLayout(contentWidget);
    rootLayout->setContentsMargins(18, 18, 18, 18);
    rootLayout->setSpacing(16);
    scrollArea->setWidget(contentWidget);

    m_robotGroup = makeGroup(contentWidget);
    auto *robotLayout = new QGridLayout(m_robotGroup);
    robotLayout->setContentsMargins(26, 30, 26, 24);
    robotLayout->setHorizontalSpacing(18);
    robotLayout->setVerticalSpacing(18);

    m_upButton = makeMotionButton(DirectionButton::Symbol::Up, m_robotGroup, QColor("#16c7f3"));
    m_downButton = makeMotionButton(DirectionButton::Symbol::Down, m_robotGroup, QColor("#16c7f3"));
    m_toCstButton = makeMotionButton(DirectionButton::Symbol::Left, m_robotGroup, QColor("#35d184"));
    m_toHostButton = makeMotionButton(DirectionButton::Symbol::Right, m_robotGroup, QColor("#35d184"));
    m_homeHButton = makeMotionButton(DirectionButton::Symbol::Home, m_robotGroup, QColor("#85e8ff"));
    m_homeVButton = makeMotionButton(DirectionButton::Symbol::Home, m_robotGroup, QColor("#85e8ff"));
    m_robotPauseButton = makeMotionButton(DirectionButton::Symbol::Stop, m_robotGroup, QColor("#ffcf5a"));

    robotLayout->addWidget(m_upButton, 0, 1);
    robotLayout->addWidget(m_toCstButton, 1, 0);
    robotLayout->addWidget(m_robotPauseButton, 1, 1);
    robotLayout->addWidget(m_toHostButton, 1, 2);
    robotLayout->addWidget(m_downButton, 2, 1);
    robotLayout->addWidget(m_homeHButton, 3, 0);
    robotLayout->addWidget(m_homeVButton, 3, 2);
    for (int column = 0; column < 3; ++column) {
        robotLayout->setColumnStretch(column, 1);
    }

    m_plateGroup = makeGroup(contentWidget);
    auto *plateLayout = new QGridLayout(m_plateGroup);
    plateLayout->setContentsMargins(22, 30, 22, 24);
    plateLayout->setHorizontalSpacing(18);
    plateLayout->setVerticalSpacing(18);

    m_plateHalfUpButton = makeMotionButton(DirectionButton::Symbol::Up, m_plateGroup, QColor("#12bff0"));
    m_plateHalfDownButton = makeMotionButton(DirectionButton::Symbol::Down, m_plateGroup, QColor("#12bff0"));
    m_platePauseButton = makeMotionButton(DirectionButton::Symbol::Stop, m_plateGroup, QColor("#ffcf5a"));
    m_plateUpButton = makeMotionButton(DirectionButton::Symbol::Process, m_plateGroup, QColor("#61e294"));

    plateLayout->addWidget(m_plateHalfUpButton, 0, 1);
    plateLayout->addWidget(m_plateUpButton, 1, 0);
    plateLayout->addWidget(m_platePauseButton, 1, 1);
    plateLayout->addWidget(m_plateHalfDownButton, 2, 1);
    for (int column = 0; column < 2; ++column) {
        plateLayout->setColumnStretch(column, 1);
    }

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(20);
    grid->setVerticalSpacing(20);

    m_toolGroup = makeGroup(contentWidget);
    auto *toolLayout = new QGridLayout(m_toolGroup);
    toolLayout->setContentsMargins(20, 30, 20, 24);
    toolLayout->setHorizontalSpacing(18);
    toolLayout->setVerticalSpacing(18);

    m_armRotatePositiveButton = makeMotionButton(DirectionButton::Symbol::RotatePositive, m_toolGroup, QColor("#1bd5f5"));
    m_armRotateNegativeButton = makeMotionButton(DirectionButton::Symbol::RotateNegative, m_toolGroup, QColor("#1bd5f5"));
    m_gripperOpenButton = makeMotionButton(DirectionButton::Symbol::Unlock, m_toolGroup, QColor("#49df91"));
    m_gripperCloseButton = makeMotionButton(DirectionButton::Symbol::Lock, m_toolGroup, QColor("#49df91"));
    m_endToOriginButton = makeMotionButton(DirectionButton::Symbol::Left, m_toolGroup, QColor("#8be7ff"));
    m_endToTranslationButton = makeMotionButton(DirectionButton::Symbol::Right, m_toolGroup, QColor("#8be7ff"));
    m_shellLockButton = makeMotionButton(DirectionButton::Symbol::Lock, m_toolGroup, QColor("#f7c65a"));
    m_shellUnlockButton = makeMotionButton(DirectionButton::Symbol::Unlock, m_toolGroup, QColor("#f7c65a"));
    m_doorLockButton = makeMotionButton(DirectionButton::Symbol::Lock, m_toolGroup, QColor("#ff9c62"));
    m_doorUnlockButton = makeMotionButton(DirectionButton::Symbol::Unlock, m_toolGroup, QColor("#ff9c62"));

    toolLayout->addWidget(m_gripperOpenButton, 0, 0);
    toolLayout->addWidget(m_gripperCloseButton, 0, 1);
    toolLayout->addWidget(m_endToOriginButton, 1, 0);
    toolLayout->addWidget(m_shellLockButton, 1, 1);
    toolLayout->addWidget(m_shellUnlockButton, 2, 0);
    toolLayout->addWidget(m_doorLockButton, 2, 1);
    toolLayout->addWidget(m_doorUnlockButton, 3, 0);
    toolLayout->addWidget(m_armRotateNegativeButton, 3, 1);
    toolLayout->addWidget(m_armRotatePositiveButton, 4, 0);
    toolLayout->addWidget(m_endToTranslationButton, 4, 1);
    for (int column = 0; column < 2; ++column) {
        toolLayout->setColumnStretch(column, 1);
    }

    m_laserGroup = makeGroup(contentWidget);
    auto *laserLayout = new QGridLayout(m_laserGroup);
    laserLayout->setContentsMargins(20, 30, 20, 24);
    laserLayout->setHorizontalSpacing(18);
    laserLayout->setVerticalSpacing(18);

    m_cstLaserOnButton = makeMotionButton(DirectionButton::Symbol::Right, m_laserGroup, QColor("#19d99b"));
    m_cstLaserOffButton = makeMotionButton(DirectionButton::Symbol::Stop, m_laserGroup, QColor("#ff926a"));
    m_protrusionLaserOnButton = makeMotionButton(DirectionButton::Symbol::Right, m_laserGroup, QColor("#19d99b"));
    m_protrusionLaserOffButton = makeMotionButton(DirectionButton::Symbol::Stop, m_laserGroup, QColor("#ff926a"));
    m_waferLaserOnButton = makeMotionButton(DirectionButton::Symbol::Right, m_laserGroup, QColor("#19d99b"));
    m_waferLaserOffButton = makeMotionButton(DirectionButton::Symbol::Stop, m_laserGroup, QColor("#ff926a"));

    laserLayout->addWidget(m_cstLaserOnButton, 0, 0);
    laserLayout->addWidget(m_cstLaserOffButton, 0, 1);
    laserLayout->addWidget(m_protrusionLaserOnButton, 1, 0);
    laserLayout->addWidget(m_protrusionLaserOffButton, 1, 1);
    laserLayout->addWidget(m_waferLaserOnButton, 2, 0);
    laserLayout->addWidget(m_waferLaserOffButton, 2, 1);
    for (int column = 0; column < 2; ++column) {
        laserLayout->setColumnStretch(column, 1);
    }

    m_processGroup = makeGroup(contentWidget);
    auto *processLayout = new QGridLayout(m_processGroup);
    processLayout->setContentsMargins(20, 30, 20, 24);
    processLayout->setHorizontalSpacing(18);
    processLayout->setVerticalSpacing(18);

    m_interlockEnableButton = makeMotionButton(DirectionButton::Symbol::Lock, m_processGroup, QColor("#48db9b"));
    m_interlockDisableButton = makeMotionButton(DirectionButton::Symbol::Unlock, m_processGroup, QColor("#ff986f"));
    m_interlockHostSelectButton = makeMotionButton(DirectionButton::Symbol::Right, m_processGroup, QColor("#8be7ff"));
    m_robotCycleButton = makeMotionButton(DirectionButton::Symbol::Process, m_processGroup, QColor("#1bc7f5"));
    m_loadUnloadCycleButton = makeMotionButton(DirectionButton::Symbol::Process, m_processGroup, QColor("#1bc7f5"));
    m_loadCycleButton = makeMotionButton(DirectionButton::Symbol::Up, m_processGroup, QColor("#5de28e"));
    m_unloadCycleButton = makeMotionButton(DirectionButton::Symbol::Down, m_processGroup, QColor("#5de28e"));
    m_processHomeButton = makeMotionButton(DirectionButton::Symbol::Home, m_processGroup, QColor("#82eaff"));
    m_processLoadButton = makeMotionButton(DirectionButton::Symbol::Up, m_processGroup, QColor("#82eaff"));
    m_processUnloadButton = makeMotionButton(DirectionButton::Symbol::Down, m_processGroup, QColor("#82eaff"));
    m_loadOnlyButton = makeMotionButton(DirectionButton::Symbol::Up, m_processGroup, QColor("#49df91"));
    m_unloadOnlyButton = makeMotionButton(DirectionButton::Symbol::Down, m_processGroup, QColor("#49df91"));
    m_mappingEnableButton = makeMotionButton(DirectionButton::Symbol::Lock, m_processGroup, QColor("#f7c65a"));
    m_mappingStartButton = makeMotionButton(DirectionButton::Symbol::Process, m_processGroup, QColor("#f7c65a"));

    processLayout->addWidget(m_interlockEnableButton, 0, 0);
    processLayout->addWidget(m_interlockDisableButton, 0, 1);
    processLayout->addWidget(m_interlockHostSelectButton, 1, 0);
    processLayout->addWidget(m_robotCycleButton, 1, 1);
    processLayout->addWidget(m_loadUnloadCycleButton, 2, 0);
    processLayout->addWidget(m_processHomeButton, 2, 1);
    processLayout->addWidget(m_processLoadButton, 3, 0);
    processLayout->addWidget(m_processUnloadButton, 3, 1);
    processLayout->addWidget(m_mappingStartButton, 4, 0);
    processLayout->addWidget(m_loadCycleButton, 4, 1);
    processLayout->addWidget(m_unloadCycleButton, 5, 0);
    processLayout->addWidget(m_loadOnlyButton, 5, 1);
    processLayout->addWidget(m_unloadOnlyButton, 6, 0);
    processLayout->addWidget(m_mappingEnableButton, 6, 1);
    for (int column = 0; column < 2; ++column) {
        processLayout->setColumnStretch(column, 1);
    }

    // 对照 SJTC-SM-Main_V3.3-P 的 HandleTeachCommand：
    // 下列命令当前主板没有处理分支，先从界面隐藏，避免用户点击后误判为设备异常。
    const QList<QAbstractButton *> unsupportedByMainBoard = {
        m_armRotatePositiveButton,
        m_armRotateNegativeButton,
        m_endToTranslationButton,
        m_loadCycleButton,
        m_unloadCycleButton,
        m_loadOnlyButton,
        m_unloadOnlyButton,
        m_mappingEnableButton,
    };
    for (QAbstractButton *button : unsupportedByMainBoard) {
        if (button != nullptr) {
            button->setEnabled(false);
            button->setVisible(false);
        }
    }

    // 三列卡片式排版：左侧主运动，中间执行器/激光，右侧流程动作，最大化时可自然铺开。
    grid->addWidget(m_robotGroup, 0, 0, 2, 1);
    grid->addWidget(m_plateGroup, 2, 0);
    grid->addWidget(m_toolGroup, 0, 1, 2, 1);
    grid->addWidget(m_laserGroup, 2, 1);
    grid->addWidget(m_processGroup, 0, 2, 3, 1);
    grid->setColumnStretch(0, 3);
    grid->setColumnStretch(1, 2);
    grid->setColumnStretch(2, 2);
    rootLayout->addLayout(grid);

    m_stopButton = new QPushButton(contentWidget);
    m_stopButton->setObjectName(QStringLiteral("dangerButton"));
    m_stopButton->setMinimumHeight(46);
    rootLayout->addWidget(m_stopButton);
    rootLayout->addStretch();

    // 页面只发出 clicked 信号，由主窗口统一转给 DeviceService，避免 UI 与协议层耦合。
    connect(m_upButton, &QAbstractButton::clicked, this, &ManualControlPage::robotUpClicked);
    connect(m_downButton, &QAbstractButton::clicked, this, &ManualControlPage::robotDownClicked);
    connect(m_toCstButton, &QAbstractButton::clicked, this, &ManualControlPage::robotToCstClicked);
    connect(m_toHostButton, &QAbstractButton::clicked, this, &ManualControlPage::robotToHostClicked);
    connect(m_homeHButton, &QAbstractButton::clicked, this, &ManualControlPage::robotHomeHClicked);
    connect(m_homeVButton, &QAbstractButton::clicked, this, &ManualControlPage::robotHomeVClicked);
    connect(m_robotPauseButton, &QAbstractButton::clicked, this, &ManualControlPage::robotPauseClicked);
    connect(m_plateHalfUpButton, &QAbstractButton::clicked, this, &ManualControlPage::plateHalfUpClicked);
    connect(m_plateHalfDownButton, &QAbstractButton::clicked, this, &ManualControlPage::plateHalfDownClicked);
    connect(m_platePauseButton, &QAbstractButton::clicked, this, &ManualControlPage::platePauseClicked);
    connect(m_plateUpButton, &QAbstractButton::clicked, this, &ManualControlPage::plateUpClicked);
    connect(m_cstLaserOnButton, &QAbstractButton::clicked, this, &ManualControlPage::cstLaserOnClicked);
    connect(m_cstLaserOffButton, &QAbstractButton::clicked, this, &ManualControlPage::cstLaserOffClicked);
    connect(m_protrusionLaserOnButton, &QAbstractButton::clicked, this, &ManualControlPage::protrusionLaserOnClicked);
    connect(m_protrusionLaserOffButton, &QAbstractButton::clicked, this, &ManualControlPage::protrusionLaserOffClicked);
    connect(m_waferLaserOnButton, &QAbstractButton::clicked, this, &ManualControlPage::waferLaserOnClicked);
    connect(m_waferLaserOffButton, &QAbstractButton::clicked, this, &ManualControlPage::waferLaserOffClicked);
    connect(m_gripperOpenButton, &QAbstractButton::clicked, this, &ManualControlPage::gripperOpenClicked);
    connect(m_gripperCloseButton, &QAbstractButton::clicked, this, &ManualControlPage::gripperCloseClicked);
    connect(m_endToOriginButton, &QAbstractButton::clicked, this, &ManualControlPage::endToOriginClicked);
    connect(m_shellLockButton, &QAbstractButton::clicked, this, &ManualControlPage::shellLockClicked);
    connect(m_shellUnlockButton, &QAbstractButton::clicked, this, &ManualControlPage::shellUnlockClicked);
    connect(m_doorLockButton, &QAbstractButton::clicked, this, &ManualControlPage::doorLockClicked);
    connect(m_doorUnlockButton, &QAbstractButton::clicked, this, &ManualControlPage::doorUnlockClicked);
    connect(m_interlockEnableButton, &QAbstractButton::clicked, this, &ManualControlPage::interlockEnableClicked);
    connect(m_interlockDisableButton, &QAbstractButton::clicked, this, &ManualControlPage::interlockDisableClicked);
    connect(m_interlockHostSelectButton, &QAbstractButton::clicked, this, &ManualControlPage::interlockHostSelectClicked);
    connect(m_robotCycleButton, &QAbstractButton::clicked, this, &ManualControlPage::robotLoadUnloadCycleClicked);
    connect(m_loadUnloadCycleButton, &QAbstractButton::clicked, this, &ManualControlPage::loadUnloadCycleClicked);
    connect(m_processHomeButton, &QAbstractButton::clicked, this, &ManualControlPage::processHomeClicked);
    connect(m_processLoadButton, &QAbstractButton::clicked, this, &ManualControlPage::processLoadClicked);
    connect(m_processUnloadButton, &QAbstractButton::clicked, this, &ManualControlPage::processUnloadClicked);
    connect(m_mappingStartButton, &QAbstractButton::clicked, this, &ManualControlPage::mappingStartClicked);
    connect(m_stopButton, &QPushButton::clicked, this, &ManualControlPage::emergencyStopClicked);

    applyLanguage();
}

void ManualControlPage::applyLanguage()
{
    auto &lang = LanguageManager::instance();

    m_robotGroup->setTitle(lang.choose(zh(u8"机械手方向控制"), QStringLiteral("Robot Direction")));
    m_plateGroup->setTitle(lang.choose(zh(u8"升降平台"), QStringLiteral("Plate Motion")));
    m_laserGroup->setTitle(lang.choose(zh(u8"激光输出"), QStringLiteral("Laser Output")));
    m_toolGroup->setTitle(lang.choose(zh(u8"手臂 / 末端 / 夹爪"), QStringLiteral("Arm / End / Gripper")));
    m_processGroup->setTitle(lang.choose(zh(u8"联锁 / 流程动作"), QStringLiteral("Interlock / Process")));

    m_upButton->setText(lang.choose(zh(u8"上升"), QStringLiteral("Up")));
    m_downButton->setText(lang.choose(zh(u8"下降"), QStringLiteral("Down")));
    m_toCstButton->setText(lang.choose(zh(u8"到CST"), QStringLiteral("To CST")));
    m_toHostButton->setText(lang.choose(zh(u8"到Host"), QStringLiteral("To Host")));
    m_homeHButton->setText(lang.choose(zh(u8"H回零"), QStringLiteral("Home H")));
    m_homeVButton->setText(lang.choose(zh(u8"V回零"), QStringLiteral("Home V")));
    m_robotPauseButton->setText(lang.choose(zh(u8"暂停"), QStringLiteral("Pause")));

    m_plateHalfUpButton->setText(lang.choose(zh(u8"半程上升"), QStringLiteral("Half Up")));
    m_plateHalfDownButton->setText(lang.choose(zh(u8"半程下降"), QStringLiteral("Half Down")));
    m_platePauseButton->setText(lang.choose(zh(u8"暂停"), QStringLiteral("Pause")));
    m_plateUpButton->setText(lang.choose(zh(u8"Mapping示教"), QStringLiteral("Mapping Teach")));

    m_cstLaserOnButton->setText(lang.choose(zh(u8"CST开"), QStringLiteral("CST ON")));
    m_cstLaserOffButton->setText(lang.choose(zh(u8"CST关"), QStringLiteral("CST OFF")));
    m_protrusionLaserOnButton->setText(lang.choose(zh(u8"突出开"), QStringLiteral("Protrusion ON")));
    m_protrusionLaserOffButton->setText(lang.choose(zh(u8"突出关"), QStringLiteral("Protrusion OFF")));
    m_waferLaserOnButton->setText(lang.choose(zh(u8"晶圆开"), QStringLiteral("Wafer ON")));
    m_waferLaserOffButton->setText(lang.choose(zh(u8"晶圆关"), QStringLiteral("Wafer OFF")));

    m_armRotatePositiveButton->setText(lang.choose(zh(u8"旋转+"), QStringLiteral("Rotate +")));
    m_armRotateNegativeButton->setText(lang.choose(zh(u8"旋转-"), QStringLiteral("Rotate -")));
    m_gripperOpenButton->setText(lang.choose(zh(u8"夹爪开"), QStringLiteral("Gripper Open")));
    m_gripperCloseButton->setText(lang.choose(zh(u8"夹爪关"), QStringLiteral("Gripper Close")));
    m_endToOriginButton->setText(lang.choose(zh(u8"末端原点"), QStringLiteral("End Origin")));
    m_endToTranslationButton->setText(lang.choose(zh(u8"末端平移"), QStringLiteral("End Translate")));
    m_shellLockButton->setText(lang.choose(zh(u8"壳锁"), QStringLiteral("Shell Lock")));
    m_shellUnlockButton->setText(lang.choose(zh(u8"壳解锁"), QStringLiteral("Shell Unlock")));
    m_doorLockButton->setText(lang.choose(zh(u8"门锁"), QStringLiteral("Door Lock")));
    m_doorUnlockButton->setText(lang.choose(zh(u8"门解锁"), QStringLiteral("Door Unlock")));

    m_interlockEnableButton->setText(lang.choose(zh(u8"联锁使能"), QStringLiteral("Interlock ON")));
    m_interlockDisableButton->setText(lang.choose(zh(u8"联锁关闭"), QStringLiteral("Interlock OFF")));
    m_interlockHostSelectButton->setText(lang.choose(zh(u8"主机切换"), QStringLiteral("Host Select")));
    m_robotCycleButton->setText(lang.choose(zh(u8"机械手循环"), QStringLiteral("Robot Cycle")));
    m_loadCycleButton->setText(lang.choose(zh(u8"LOAD循环"), QStringLiteral("Load Cycle")));
    m_unloadCycleButton->setText(lang.choose(zh(u8"UNLOAD循环"), QStringLiteral("Unload Cycle")));
    m_loadUnloadCycleButton->setText(lang.choose(zh(u8"上下料循环"), QStringLiteral("Load/Unload")));
    m_processHomeButton->setText(QStringLiteral("HOME"));
    m_processLoadButton->setText(QStringLiteral("LOAD"));
    m_processUnloadButton->setText(QStringLiteral("UNLOAD"));
    m_loadOnlyButton->setText(lang.choose(zh(u8"仅上料"), QStringLiteral("Load Only")));
    m_unloadOnlyButton->setText(lang.choose(zh(u8"仅下料"), QStringLiteral("Unload Only")));
    m_mappingEnableButton->setText(lang.choose(zh(u8"允许Mapping"), QStringLiteral("Mapping Enable")));
    m_mappingStartButton->setText(lang.choose(zh(u8"开始Mapping"), QStringLiteral("Mapping Start")));
    m_stopButton->setText(lang.choose(zh(u8"急停 / 停止"), QStringLiteral("EMO / Stop")));

    syncTooltips({m_upButton, m_downButton, m_toCstButton, m_toHostButton, m_homeHButton, m_homeVButton,
                  m_robotPauseButton, m_plateHalfUpButton, m_plateHalfDownButton, m_platePauseButton,
                  m_plateUpButton, m_cstLaserOnButton, m_cstLaserOffButton, m_protrusionLaserOnButton,
                  m_protrusionLaserOffButton, m_waferLaserOnButton, m_waferLaserOffButton,
                  m_armRotatePositiveButton, m_armRotateNegativeButton, m_gripperOpenButton,
                  m_gripperCloseButton, m_endToOriginButton, m_endToTranslationButton, m_shellLockButton,
                  m_shellUnlockButton, m_doorLockButton, m_doorUnlockButton, m_interlockEnableButton,
                  m_interlockDisableButton, m_interlockHostSelectButton, m_robotCycleButton,
                  m_loadCycleButton, m_unloadCycleButton, m_loadUnloadCycleButton, m_processHomeButton,
                  m_processLoadButton, m_processUnloadButton, m_loadOnlyButton, m_unloadOnlyButton,
                  m_mappingEnableButton, m_mappingStartButton});
}
