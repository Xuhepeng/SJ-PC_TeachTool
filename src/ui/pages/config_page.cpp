#include "ui/pages/config_page.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QStringList>
#include <QScrollArea>
#include <QSettings>
#include <QVBoxLayout>

#include "ui/language_manager.h"

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}

void addPolarityRow(
    QVBoxLayout *layout,
    const QString &label,
    qint32 sensorType,
    ConfigPage *page)
{
    // 传感器极性页的每一行都对应原示教器中的一个 NPN/PNP 切换项。
    auto *rowWidget = new QWidget(layout->parentWidget());
    auto *rowLayout = new QHBoxLayout(rowWidget);
    rowLayout->setContentsMargins(0, 0, 0, 0);

    auto *labelWidget = new QLabel(label, rowWidget);
    auto *npnButton = new QPushButton(QStringLiteral("NPN"), rowWidget);
    auto *pnpButton = new QPushButton(QStringLiteral("PNP"), rowWidget);

    rowLayout->addWidget(labelWidget, 1);
    rowLayout->addWidget(npnButton);
    rowLayout->addWidget(pnpButton);
    layout->addWidget(rowWidget);

    QObject::connect(npnButton, &QPushButton::clicked, page, [page, sensorType]() {
        emit page->setSensorPolarityClicked(sensorType, false);
    });
    QObject::connect(pnpButton, &QPushButton::clicked, page, [page, sensorType]() {
        emit page->setSensorPolarityClicked(sensorType, true);
    });
}
}

ConfigPage::ConfigPage(QWidget *parent)
    : QWidget(parent)
{
    // Purge 主动读取使用独立定时器，开启后按设定秒数循环触发 FC=1。
    m_purgeAutoReadTimer.setSingleShot(false);
    // 参数页内容较多，这里统一放进滚动区域，避免窗口缩小时控件被裁掉。
    auto *pageLayout = new QVBoxLayout(this);
    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    pageLayout->addWidget(scrollArea);

    auto *contentWidget = new QWidget(scrollArea);
    auto *contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setSpacing(12);
    scrollArea->setWidget(contentWidget);

    m_coreGroup = new QGroupBox(contentWidget);
    auto *coreLayout = new QVBoxLayout(m_coreGroup);
    // Core Parameters：主配置区，当前主板参数写入统一走 0x98 + 参数 ID。
    addNumericConfigRow(coreLayout, QStringLiteral("base_height"), QStringLiteral("BaseHeightDifference"), 0x98, 0x01, QStringLiteral("Set BaseHeightDifference"));
    addNumericConfigRow(coreLayout, QStringLiteral("door_lock"), QStringLiteral("DoorLockAngle"), 0x98, 0x02, QStringLiteral("Set DoorLockAngle"));
    addNumericConfigRow(coreLayout, QStringLiteral("door_unlock"), QStringLiteral("DoorUnlockAngle"), 0x98, 0x03, QStringLiteral("Set DoorUnlockAngle"));
    addNumericConfigRow(coreLayout, QStringLiteral("type_of_cst"), QStringLiteral("Type_of_CST"), 0x98, 0x09, QStringLiteral("Set Type_of_CST"));
    addNumericConfigRow(coreLayout, QStringLiteral("type_of_equipment"), QStringLiteral("Type_of_equipment"), 0x98, 0x0A, QStringLiteral("Set Type_of_equipment"));
    addNumericConfigRow(coreLayout, QStringLiteral("port_id"), QStringLiteral("PortID"), 0x98, 0x78, QStringLiteral("Set PortID"));

    m_thresholdGroup = new QGroupBox(contentWidget);
    auto *thresholdLayout = new QVBoxLayout(m_thresholdGroup);
    addNumericConfigRow(thresholdLayout, QStringLiteral("wafer_cross_threshold"), QStringLiteral("WaferCrossThreshold"), 0x98, 0x06, QStringLiteral("Set WaferCrossThreshold"));
    addNumericConfigRow(thresholdLayout, QStringLiteral("wafer_pile_threshold"), QStringLiteral("WaferPileThreshold"), 0x98, 0x07, QStringLiteral("Set WaferPileThreshold"));
    addNumericConfigRow(thresholdLayout, QStringLiteral("griper_force_th"), QStringLiteral("Griper_Force_TH"), 0x98, 0x08, QStringLiteral("Set Griper_Force_TH"));

    m_advancedGroup = new QGroupBox(contentWidget);
    auto *advancedLayout = new QVBoxLayout(m_advancedGroup);
    // 当前主板版本里，这组主要对应 Config4 页面里的 CIA/E84/Slot/Manufacturer/EAP 等配置。
    addNumericConfigRow(advancedLayout, QStringLiteral("cia_switch"), QStringLiteral("CIA_Switch"), 0x98, 0x70, QStringLiteral("Set CIA_Switch"));
    addNumericConfigRow(advancedLayout, QStringLiteral("slot"), QStringLiteral("Slot"), 0x98, 0x7C, QStringLiteral("Set Slot"));
    addNumericConfigRow(advancedLayout, QStringLiteral("manufacturer"), QStringLiteral("Manufacturer"), 0x98, 0x7D, QStringLiteral("Set Manufacturer"));
    addNumericConfigRow(advancedLayout, QStringLiteral("eap"), QStringLiteral("EAP"), 0x98, 0x7E, QStringLiteral("Set EAP"));
    addNumericConfigRow(advancedLayout, QStringLiteral("mnat_bistage"), QStringLiteral("MnAt_BiStage"), 0x98, 0x81, QStringLiteral("Set MnAt_BiStage"));

    m_sensorPolarityGroup = new QGroupBox(contentWidget);
    auto *sensorLayout = new QVBoxLayout(m_sensorPolarityGroup);
    // 这一组直接对齐原示教器的“传感器极性配置”和 TAG / RF 切换。
    m_sensorHintLabel = new QLabel(m_sensorPolarityGroup);
    m_sensorHintLabel->setWordWrap(true);
    sensorLayout->addWidget(m_sensorHintLabel);
    addPolarityRow(sensorLayout, QStringLiteral("Protrusion"), 1, this);
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("sensor_protrusion_polarity"), QStringLiteral("Protrusion Current"), QStringLiteral("--"));
    addPolarityRow(sensorLayout, QStringLiteral("Mapping"), 2, this);
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("sensor_mapping_polarity"), QStringLiteral("Mapping Current"), QStringLiteral("--"));
    addPolarityRow(sensorLayout, QStringLiteral("CST"), 3, this);
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("sensor_cst_polarity"), QStringLiteral("CST Current"), QStringLiteral("--"));
    addPolarityRow(sensorLayout, QStringLiteral("PIP"), 4, this);
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("sensor_pip_polarity"), QStringLiteral("PIP Current"), QStringLiteral("--"));
    addPolarityRow(sensorLayout, QStringLiteral("LimPosi"), 5, this);
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("sensor_limposi_polarity"), QStringLiteral("LimPosi Current"), QStringLiteral("--"));

    auto *tagRfRow = new QWidget(m_sensorPolarityGroup);
    auto *tagRfLayout = new QHBoxLayout(tagRfRow);
    tagRfLayout->setContentsMargins(0, 0, 0, 0);
    m_tagRfLabel = new QLabel(tagRfRow);
    m_tagRfCombo = new QComboBox(tagRfRow);
    m_tagRfWriteButton = new QPushButton(tagRfRow);
    tagRfLayout->addWidget(m_tagRfLabel, 1);
    tagRfLayout->addWidget(m_tagRfCombo, 1);
    tagRfLayout->addWidget(m_tagRfWriteButton);
    sensorLayout->addWidget(tagRfRow);
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("sensor_tag_rf_mode"), QStringLiteral("Communication Current"), QStringLiteral("--"));
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("disable_side_sensor"), QStringLiteral("Disable Side Sensor"), QStringLiteral("--"));
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("disable_mapping_alarm"), QStringLiteral("Disable Mapping Alarm"), QStringLiteral("--"));
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("pio_enabled"), QStringLiteral("PIO Enabled"), QStringLiteral("--"));
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("gta_load_mapping_enabled"), QStringLiteral("GTA Load Mapping"), QStringLiteral("--"));
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("single_run_mode"), QStringLiteral("Single Run Mode"), QStringLiteral("--"));
    addReadOnlyConfigRow(sensorLayout, QStringLiteral("e87_mode_enabled"), QStringLiteral("E87 Mode"), QStringLiteral("--"));

    m_motorTuningGroup = new QGroupBox(contentWidget);
    auto *motorLayout = new QVBoxLayout(m_motorTuningGroup);
    // 电机调参严格按当前主板 ParameterSetHandle 支持的参数 ID 暴露。
    addNumericConfigRow(motorLayout, QStringLiteral("plate_with_cst_max_speed"), QStringLiteral("Plate With CST MaxSpeed"), 0x98, 0x20, QStringLiteral("Set Plate With CST MaxSpeed"));
    addNumericConfigRow(motorLayout, QStringLiteral("plate_with_cst_acc_time"), QStringLiteral("Plate With CST AccTime"), 0x98, 0x21, QStringLiteral("Set Plate With CST AccTime"));
    addNumericConfigRow(motorLayout, QStringLiteral("plate_with_cst_dec_time"), QStringLiteral("Plate With CST DecTime"), 0x98, 0x22, QStringLiteral("Set Plate With CST DecTime"));
    addNumericConfigRow(motorLayout, QStringLiteral("plate_with_cst_stuck"), QStringLiteral("Plate With CST Stuck"), 0x98, 0x23, QStringLiteral("Set Plate With CST Stuck"));
    addNumericConfigRow(motorLayout, QStringLiteral("plate_with_cst_brake"), QStringLiteral("Plate With CST Brake"), 0x98, 0x24, QStringLiteral("Set Plate With CST Brake"));
    addNumericConfigRow(motorLayout, QStringLiteral("dm_horizontal_speed"), QStringLiteral("DM Horizontal Speed"), 0x98, 0x27, QStringLiteral("Set DM Horizontal Speed"));
    addNumericConfigRow(motorLayout, QStringLiteral("rh_with_cst_max_speed"), QStringLiteral("RH With CST MaxSpeed"), 0x98, 0x30, QStringLiteral("Set RH With CST MaxSpeed"));
    addNumericConfigRow(motorLayout, QStringLiteral("rh_without_cst_max_speed"), QStringLiteral("RH Without CST MaxSpeed"), 0x98, 0x31, QStringLiteral("Set RH Without CST MaxSpeed"));
    addNumericConfigRow(motorLayout, QStringLiteral("rh_with_cst_acc_time"), QStringLiteral("RH With CST AccTime"), 0x98, 0x32, QStringLiteral("Set RH With CST AccTime"));
    addNumericConfigRow(motorLayout, QStringLiteral("rh_without_cst_acc_time"), QStringLiteral("RH Without CST AccTime"), 0x98, 0x33, QStringLiteral("Set RH Without CST AccTime"));
    addNumericConfigRow(motorLayout, QStringLiteral("rh_with_cst_dec_time"), QStringLiteral("RH With CST DecTime"), 0x98, 0x34, QStringLiteral("Set RH With CST DecTime"));
    addNumericConfigRow(motorLayout, QStringLiteral("rh_without_cst_dec_time"), QStringLiteral("RH Without CST DecTime"), 0x98, 0x35, QStringLiteral("Set RH Without CST DecTime"));
    addNumericConfigRow(motorLayout, QStringLiteral("rh_with_cst_stuck"), QStringLiteral("RH With CST Stuck"), 0x98, 0x36, QStringLiteral("Set RH With CST Stuck"));
    addNumericConfigRow(motorLayout, QStringLiteral("rv_with_cst_max_speed"), QStringLiteral("RV With CST MaxSpeed"), 0x98, 0x40, QStringLiteral("Set RV With CST MaxSpeed"));
    addNumericConfigRow(motorLayout, QStringLiteral("rv_without_cst_max_speed"), QStringLiteral("RV Without CST MaxSpeed"), 0x98, 0x41, QStringLiteral("Set RV Without CST MaxSpeed"));
    addNumericConfigRow(motorLayout, QStringLiteral("rv_with_cst_acc_time"), QStringLiteral("RV With CST AccTime"), 0x98, 0x42, QStringLiteral("Set RV With CST AccTime"));
    addNumericConfigRow(motorLayout, QStringLiteral("rv_without_cst_acc_time"), QStringLiteral("RV Without CST AccTime"), 0x98, 0x43, QStringLiteral("Set RV Without CST AccTime"));
    addNumericConfigRow(motorLayout, QStringLiteral("rv_with_cst_dec_time"), QStringLiteral("RV With CST DecTime"), 0x98, 0x44, QStringLiteral("Set RV With CST DecTime"));
    addNumericConfigRow(motorLayout, QStringLiteral("rv_without_cst_dec_time"), QStringLiteral("RV Without CST DecTime"), 0x98, 0x45, QStringLiteral("Set RV Without CST DecTime"));
    addNumericConfigRow(motorLayout, QStringLiteral("rv_with_cst_stuck"), QStringLiteral("RV With CST Stuck"), 0x98, 0x46, QStringLiteral("Set RV With CST Stuck"));
    addNumericConfigRow(motorLayout, QStringLiteral("motor_type"), QStringLiteral("Motor Type"), 0x98, 0x60, QStringLiteral("Set Motor Type"));

    m_purgeGroup = new QGroupBox(contentWidget);
    auto *purgeLayout = new QVBoxLayout(m_purgeGroup);
    // Purge 这块既有普通开关，也有 FC=0/1/2/3 读取和参数写入，所以单独成组。
    m_purgeHintLabel = new QLabel(m_purgeGroup);
    m_purgeHintLabel->setWordWrap(true);
    purgeLayout->addWidget(m_purgeHintLabel);

    auto *purgeEnableRow = new QWidget(m_purgeGroup);
    auto *purgeEnableLayout = new QHBoxLayout(purgeEnableRow);
    purgeEnableLayout->setContentsMargins(0, 0, 0, 0);
    m_purgeEnableCheck = new QCheckBox(purgeEnableRow);
    m_purgeEnableWriteButton = new QPushButton(purgeEnableRow);
    purgeEnableLayout->addWidget(m_purgeEnableCheck, 1);
    purgeEnableLayout->addWidget(m_purgeEnableWriteButton);
    purgeEnableLayout->addStretch();
    purgeLayout->addWidget(purgeEnableRow);
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_enable"), QStringLiteral("Purge Enable"), QStringLiteral("--"));

    auto *purgeReadRow = new QWidget(m_purgeGroup);
    auto *purgeReadLayout = new QHBoxLayout(purgeReadRow);
    purgeReadLayout->setContentsMargins(0, 0, 0, 0);
    m_purgeReadFc0Button = new QPushButton(purgeReadRow);
    m_purgeReadFc1Button = new QPushButton(purgeReadRow);
    m_purgeReadFc2Button = new QPushButton(purgeReadRow);
    m_purgeReadFc3Button = new QPushButton(purgeReadRow);
    purgeReadLayout->addWidget(m_purgeReadFc0Button);
    purgeReadLayout->addWidget(m_purgeReadFc1Button);
    purgeReadLayout->addWidget(m_purgeReadFc2Button);
    purgeReadLayout->addWidget(m_purgeReadFc3Button);
    purgeReadLayout->addStretch();
    purgeLayout->addWidget(purgeReadRow);

    // 这两排是 Purge 称重控制按钮，对应协议文档中的 0xA4 指令。
    auto *purgeWeighControlRow1 = new QWidget(m_purgeGroup);
    auto *purgeWeighControlRow1Layout = new QHBoxLayout(purgeWeighControlRow1);
    purgeWeighControlRow1Layout->setContentsMargins(0, 0, 0, 0);
    m_purgeWeighTareStableButton = new QPushButton(purgeWeighControlRow1);
    m_purgeWeighTareImmediateButton = new QPushButton(purgeWeighControlRow1);
    m_purgeWeighTareClearButton = new QPushButton(purgeWeighControlRow1);
    purgeWeighControlRow1Layout->addWidget(m_purgeWeighTareStableButton);
    purgeWeighControlRow1Layout->addWidget(m_purgeWeighTareImmediateButton);
    purgeWeighControlRow1Layout->addWidget(m_purgeWeighTareClearButton);
    purgeWeighControlRow1Layout->addStretch();
    purgeLayout->addWidget(purgeWeighControlRow1);

    auto *purgeWeighControlRow2 = new QWidget(m_purgeGroup);
    auto *purgeWeighControlRow2Layout = new QHBoxLayout(purgeWeighControlRow2);
    purgeWeighControlRow2Layout->setContentsMargins(0, 0, 0, 0);
    m_purgeWeighZeroStableButton = new QPushButton(purgeWeighControlRow2);
    m_purgeWeighZeroImmediateButton = new QPushButton(purgeWeighControlRow2);
    m_purgeWeighCalStartButton = new QPushButton(purgeWeighControlRow2);
    purgeWeighControlRow2Layout->addWidget(m_purgeWeighZeroStableButton);
    purgeWeighControlRow2Layout->addWidget(m_purgeWeighZeroImmediateButton);
    purgeWeighControlRow2Layout->addWidget(m_purgeWeighCalStartButton);
    purgeWeighControlRow2Layout->addStretch();
    purgeLayout->addWidget(purgeWeighControlRow2);

    // 这里增加 Purge 主动读取开关和周期输入，联调时默认只轮询传感器 FC=1。
    auto *purgeAutoReadRow = new QWidget(m_purgeGroup);
    auto *purgeAutoReadLayout = new QHBoxLayout(purgeAutoReadRow);
    purgeAutoReadLayout->setContentsMargins(0, 0, 0, 0);
    m_purgeAutoReadToggleButton = new QPushButton(purgeAutoReadRow);
    m_purgeAutoReadToggleButton->setCheckable(true);
    m_purgeAutoReadLabel = new QLabel(purgeAutoReadRow);
    m_purgeAutoReadIntervalEdit = new QLineEdit(purgeAutoReadRow);
    m_purgeAutoReadIntervalEdit->setValidator(new QIntValidator(1, 3600, m_purgeAutoReadIntervalEdit));
    m_purgeAutoReadIntervalEdit->setText(QStringLiteral("5"));
    purgeAutoReadLayout->addWidget(m_purgeAutoReadToggleButton);
    purgeAutoReadLayout->addWidget(m_purgeAutoReadLabel);
    purgeAutoReadLayout->addWidget(m_purgeAutoReadIntervalEdit);
    purgeAutoReadLayout->addStretch();
    purgeLayout->addWidget(purgeAutoReadRow);

    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_fsd_fc0"), QStringLiteral("FSD FC=0 Status"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_fsd_fc1"), QStringLiteral("FSD FC=1 Sensors"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_fsd_fc2"), QStringLiteral("FSD FC=2 Config"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_fsd_fc3"), QStringLiteral("FSD FC=3 Weigh"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_status"), QStringLiteral("STATUS"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_mode"), QStringLiteral("MODE"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_fault"), QStringLiteral("FAULT"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_cycle"), QStringLiteral("CYCLE"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_version"), QStringLiteral("VER"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_o2"), QStringLiteral("O2"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_flow"), QStringLiteral("FLOW"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_aflow"), QStringLiteral("AFLOW"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_inp"), QStringLiteral("INP"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_outp"), QStringLiteral("OUTP"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_temperature"), QStringLiteral("T"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_humidity"), QStringLiteral("H"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight"), QStringLiteral("WEIGHT"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight_unit"), QStringLiteral("UNIT"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight_valid"), QStringLiteral("VALID"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight_dynamic"), QStringLiteral("DYN"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight_mode"), QStringLiteral("WMODE"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight_status"), QStringLiteral("WST"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight_op"), QStringLiteral("OP"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight_zero_center"), QStringLiteral("ZERO_CENTER"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight_tare_ok"), QStringLiteral("TARE_OK"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight_zero_ok"), QStringLiteral("ZERO_OK"), QStringLiteral("--"));
    addReadOnlyConfigRow(purgeLayout, QStringLiteral("purge_weight_cal_ok"), QStringLiteral("CAL_OK"), QStringLiteral("--"));

    addNumericConfigRow(purgeLayout, QStringLiteral("purge_fillflow"), QStringLiteral("FILLFLOW"), -1, 0x0001, QStringLiteral("Set Purge FILLFLOW"), NumericValueMode::UnsignedDecimal2);
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_runflow"), QStringLiteral("RUNFLOW"), -1, 0x0002, QStringLiteral("Set Purge RUNFLOW"), NumericValueMode::UnsignedDecimal2);
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_target_o2"), QStringLiteral("TARGETO2"), -1, 0x0003, QStringLiteral("Set Purge TARGETO2"), NumericValueMode::UnsignedDecimal2);
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_target_humi"), QStringLiteral("TARGETHUMI"), -1, 0x0004, QStringLiteral("Set Purge TARGETHUMI"), NumericValueMode::UnsignedDecimal2);
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_pos_press_max"), QStringLiteral("POS_PRESS_MAX"), -1, 0x0005, QStringLiteral("Set Purge POS_PRESS_MAX"), NumericValueMode::UnsignedDecimal2);
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_pos_press_min"), QStringLiteral("POS_PRESS_MIN"), -1, 0x0006, QStringLiteral("Set Purge POS_PRESS_MIN"), NumericValueMode::UnsignedDecimal2);
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_neg_press_max"), QStringLiteral("NEG_PRESS_MAX"), -1, 0x0007, QStringLiteral("Set Purge NEG_PRESS_MAX"), NumericValueMode::SignedDecimal2);
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_neg_press_min"), QStringLiteral("NEG_PRESS_MIN"), -1, 0x0008, QStringLiteral("Set Purge NEG_PRESS_MIN"), NumericValueMode::SignedDecimal2);
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_external_output"), QStringLiteral("EXTERNAL_OUTPUT (0/1)"), -1, 0x0009, QStringLiteral("Set Purge EXTERNAL_OUTPUT"));
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_fill_time"), QStringLiteral("FILL_TIME (ms)"), -1, 0x000B, QStringLiteral("Set Purge FILL_TIME"));
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_weigh_enable"), QStringLiteral("WEIGH_ENABLE (0/1)"), -1, 0x000C, QStringLiteral("Set Purge WEIGH_ENABLE"));
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_weigh_cal_weight"), QStringLiteral("WEIGH_CAL_WEIGHT (g)"), -1, 0x000D, QStringLiteral("Set Purge WEIGH_CAL_WEIGHT"), NumericValueMode::UnsignedWeightGram);
    addNumericConfigRow(purgeLayout, QStringLiteral("purge_weigh_display_weight"), QStringLiteral("WEIGH_DISPLAY_WEIGHT (g)"), -1, 0x000E, QStringLiteral("Set Purge WEIGH_DISPLAY_WEIGHT"), NumericValueMode::UnsignedWeightGram);

    auto *gasTypeRow = new QWidget(m_purgeGroup);
    auto *gasTypeLayout = new QHBoxLayout(gasTypeRow);
    gasTypeLayout->setContentsMargins(0, 0, 0, 0);
    m_purgeGasTypeLabel = new QLabel(gasTypeRow);
    m_purgeGasTypeCombo = new QComboBox(gasTypeRow);
    m_purgeGasTypeWriteButton = new QPushButton(gasTypeRow);
    gasTypeLayout->addWidget(m_purgeGasTypeLabel, 1);
    gasTypeLayout->addWidget(m_purgeGasTypeCombo, 1);
    gasTypeLayout->addWidget(m_purgeGasTypeWriteButton);
    purgeLayout->addWidget(gasTypeRow);

    m_networkGroup = new QGroupBox(contentWidget);
    auto *networkLayout = new QVBoxLayout(m_networkGroup);
    addReadOnlyConfigRow(networkLayout, QStringLiteral("mac"), QStringLiteral("MAC"), QStringLiteral("--"));
    addBytesConfigRow(networkLayout, QStringLiteral("passive_ip"), QStringLiteral("Passive IP"), 0x98, 0x72, QStringLiteral("Set Passive IP"), QStringLiteral("192.168.0.10"));
    addBytesConfigRow(networkLayout, QStringLiteral("sn"), QStringLiteral("SN"), 0x98, 0x73, QStringLiteral("Set SN"), QStringLiteral("255.255.255.0"));
    addBytesConfigRow(networkLayout, QStringLiteral("gw"), QStringLiteral("GW"), 0x98, 0x74, QStringLiteral("Set GW"), QStringLiteral("192.168.0.1"));
    addBytesConfigRow(networkLayout, QStringLiteral("dns"), QStringLiteral("DNS"), 0x98, 0x75, QStringLiteral("Set DNS"), QStringLiteral("8.8.8.8"));
    addBytesConfigRow(networkLayout, QStringLiteral("active_ip"), QStringLiteral("Active IP"), 0x98, 0x77, QStringLiteral("Set Active IP"), QStringLiteral("192.168.0.20"));

    auto *e84Row = new QWidget(m_advancedGroup);
    auto *e84Layout = new QHBoxLayout(e84Row);
    e84Layout->setContentsMargins(0, 0, 0, 0);
    m_e84ModeLabel = new QLabel(e84Row);
    m_e84ModeCombo = new QComboBox(e84Row);
    m_e84ModeWriteButton = new QPushButton(e84Row);
    e84Layout->addWidget(m_e84ModeLabel, 1);
    e84Layout->addWidget(m_e84ModeCombo, 1);
    e84Layout->addWidget(m_e84ModeWriteButton);
    advancedLayout->addWidget(e84Row);

    m_presetGroup = new QGroupBox(contentWidget);
    auto *presetLayout = new QHBoxLayout(m_presetGroup);
    m_localPresetLabel = new QLabel(m_presetGroup);
    m_savePresetButton = new QPushButton(m_presetGroup);
    m_loadPresetButton = new QPushButton(m_presetGroup);
    m_exportPresetButton = new QPushButton(m_presetGroup);
    m_importPresetButton = new QPushButton(m_presetGroup);
    presetLayout->addWidget(m_localPresetLabel);
    presetLayout->addWidget(m_savePresetButton);
    presetLayout->addWidget(m_loadPresetButton);
    presetLayout->addWidget(m_exportPresetButton);
    presetLayout->addWidget(m_importPresetButton);
    presetLayout->addStretch();

    contentLayout->addWidget(m_coreGroup);
    contentLayout->addWidget(m_thresholdGroup);
    contentLayout->addWidget(m_advancedGroup);
    contentLayout->addWidget(m_sensorPolarityGroup);
    contentLayout->addWidget(m_motorTuningGroup);
    contentLayout->addWidget(m_purgeGroup);
    contentLayout->addWidget(m_networkGroup);
    contentLayout->addWidget(m_presetGroup);
    contentLayout->addStretch();

    // 页面只负责发信号，不直接操作设备，真正的串口发送由 DeviceService 完成。
    connect(m_e84ModeWriteButton, &QPushButton::clicked, this, [this]() {
        emit setE84ModeClicked(m_e84ModeCombo->currentData().toInt());
    });
    connect(m_tagRfWriteButton, &QPushButton::clicked, this, [this]() {
        emit setTagRfModeClicked(m_tagRfCombo->currentData().toInt() == 1);
    });
    connect(m_purgeGasTypeWriteButton, &QPushButton::clicked, this, [this]() {
        emit writePurgeParameterClicked(0x000A, m_purgeGasTypeCombo->currentData().toInt(), QStringLiteral("Set Purge GAS_TYPE"));
    });
    connect(m_purgeEnableWriteButton, &QPushButton::clicked, this, [this]() {
        emit setPurgeEnabledClicked(m_purgeEnableCheck->isChecked());
    });
    connect(m_purgeReadFc0Button, &QPushButton::clicked, this, [this]() {
        emit requestPurgeDataClicked(0);
    });
    connect(m_purgeReadFc1Button, &QPushButton::clicked, this, [this]() {
        emit requestPurgeDataClicked(1);
    });
    connect(m_purgeReadFc2Button, &QPushButton::clicked, this, [this]() {
        emit requestPurgeDataClicked(2);
    });
    connect(m_purgeReadFc3Button, &QPushButton::clicked, this, [this]() {
        emit requestPurgeDataClicked(3);
    });
    connect(m_purgeWeighTareStableButton, &QPushButton::clicked, this, [this]() {
        emit controlPurgeWeighClicked(0x01, QStringLiteral("Purge Weigh Tare Stable"));
    });
    connect(m_purgeWeighTareImmediateButton, &QPushButton::clicked, this, [this]() {
        emit controlPurgeWeighClicked(0x02, QStringLiteral("Purge Weigh Tare Immediate"));
    });
    connect(m_purgeWeighTareClearButton, &QPushButton::clicked, this, [this]() {
        emit controlPurgeWeighClicked(0x03, QStringLiteral("Purge Weigh Tare Clear"));
    });
    connect(m_purgeWeighZeroStableButton, &QPushButton::clicked, this, [this]() {
        emit controlPurgeWeighClicked(0x04, QStringLiteral("Purge Weigh Zero Stable"));
    });
    connect(m_purgeWeighZeroImmediateButton, &QPushButton::clicked, this, [this]() {
        emit controlPurgeWeighClicked(0x05, QStringLiteral("Purge Weigh Zero Immediate"));
    });
    connect(m_purgeWeighCalStartButton, &QPushButton::clicked, this, [this]() {
        emit controlPurgeWeighClicked(0x06, QStringLiteral("Purge Weigh Cal Start"));
    });
    connect(m_purgeAutoReadToggleButton, &QPushButton::toggled, this, [this](bool checked) {
        // 开关变化时立即更新定时器状态。
        updatePurgeAutoReadTimer();
        m_purgeAutoReadToggleButton->setText(checked ? QStringLiteral("ON") : QStringLiteral("OFF"));
    });
    connect(m_purgeAutoReadIntervalEdit, &QLineEdit::editingFinished, this, [this]() {
        // 修改周期后重新应用，已开启时无需再次手动点开关。
        updatePurgeAutoReadTimer();
    });
    connect(&m_purgeAutoReadTimer, &QTimer::timeout, this, [this]() {
        // 每次超时读取 Purge 的 SENSOR，避免连续读多类 FC 导致串口响应被覆盖。
        requestAllPurgeData();
    });
    connect(m_savePresetButton, &QPushButton::clicked, this, [this]() {
        saveLocalPreset();
    });
    connect(m_loadPresetButton, &QPushButton::clicked, this, [this]() {
        loadLocalPreset();
    });
    connect(m_exportPresetButton, &QPushButton::clicked, this, [this]() {
        exportPresetFile();
    });
    connect(m_importPresetButton, &QPushButton::clicked, this, [this]() {
        importPresetFile();
    });

    applyLanguage();
}

void ConfigPage::applyLanguage()
{
    auto &lang = LanguageManager::instance();
    const QString writeText = lang.choose(zh(u8"\u5199\u5165"), QStringLiteral("Write"));

    m_coreGroup->setTitle(lang.choose(zh(u8"\u57fa\u7840\u53c2\u6570"), QStringLiteral("Core Parameters")));
    m_thresholdGroup->setTitle(lang.choose(zh(u8"\u9608\u503c\u53c2\u6570"), QStringLiteral("Threshold Parameters")));
    m_advancedGroup->setTitle(lang.choose(zh(u8"\u5de5\u827a / \u529f\u80fd\u53c2\u6570"), QStringLiteral("Process / Feature Parameters")));
    m_sensorPolarityGroup->setTitle(lang.choose(zh(u8"\u4f20\u611f\u5668\u6781\u6027\u914d\u7f6e"), QStringLiteral("Sensor Polarity")));
    m_motorTuningGroup->setTitle(lang.choose(zh(u8"\u7535\u673a\u8fd0\u52a8\u8c03\u53c2"), QStringLiteral("Motor Motion Tuning")));
    m_purgeGroup->setTitle(lang.choose(zh(u8"Purge \u53c2\u6570"), QStringLiteral("Purge Parameters")));
    m_networkGroup->setTitle(lang.choose(zh(u8"\u7f51\u7edc\u53c2\u6570"), QStringLiteral("Network Parameters")));
    m_presetGroup->setTitle(lang.choose(zh(u8"\u672c\u5730\u9884\u8bbe"), QStringLiteral("Local Preset")));

    for (auto &entry : m_numericEntries) {
        entry.labelWidget->setText(entry.label);
        entry.writeButton->setText(writeText);
    }

    for (auto &entry : m_bytesEntries) {
        entry.labelWidget->setText(entry.label);
        entry.writeButton->setText(writeText);
    }

    for (auto &entry : m_readOnlyEntries) {
        entry.labelWidget->setText(entry.label);
    }

    m_e84ModeLabel->setText(lang.choose(zh(u8"E84 \u6a21\u5f0f"), QStringLiteral("E84 Mode")));
    m_e84ModeWriteButton->setText(writeText);
    m_sensorHintLabel->setText(
        lang.choose(
            zh(u8"\u8bf4\u660e\uff1a\u8fd9\u91cc\u5bf9\u5e94\u539f\u793a\u6559\u5668\u7684 Protrusion / Mapping / CST / PIP / LimPosi \u6781\u6027\u5207\u6362\uff0cTAG / RF \u5207\u6362\u5bf9\u5e94 0x99 / 0x9A\u3002"),
            QStringLiteral("Hint: this matches the original pendant Protrusion / Mapping / CST / PIP / LimPosi polarity switches; TAG / RF uses 0x99 / 0x9A.")));
    m_tagRfLabel->setText(lang.choose(zh(u8"TAG / RF \u901a\u4fe1\u65b9\u5f0f"), QStringLiteral("TAG / RF Communication")));
    m_tagRfWriteButton->setText(writeText);

    const int previousTagRfValue = m_tagRfCombo->currentData().toInt();
    m_tagRfCombo->clear();
    m_tagRfCombo->addItem(QStringLiteral("TAG (0x99)"), 0);
    m_tagRfCombo->addItem(QStringLiteral("RF (0x9A)"), 1);
    const int tagRfIndex = m_tagRfCombo->findData(previousTagRfValue == 1 ? 1 : 0);
    m_tagRfCombo->setCurrentIndex(tagRfIndex >= 0 ? tagRfIndex : 0);

    m_purgeHintLabel->setText(
        lang.choose(
            zh(u8"说明：流量、氧浓度、湿度和正压可输入两位小数，例如 0.01；负压可直接输入 -0.90；称重标定/显示重量按 g 输入，程序会按协议换算为 0.0001kg 原始值；GAS_TYPE 选 N2 或 XCDA。"),
            QStringLiteral("Hint: flow, O2, humidity and positive pressure accept two decimals, for example 0.01; negative pressure accepts values like -0.90; weigh calibration/display weight is entered in g and converted to the protocol's 0.0001kg raw unit; GAS_TYPE uses N2 or XCDA.")));
    m_purgeEnableCheck->setText(lang.choose(zh(u8"\u542f\u7528 Purge\uff08\u5f71\u54cd Load / Unload \u6d41\u7a0b\uff09"), QStringLiteral("Enable Purge for Load / Unload")));
    m_purgeEnableWriteButton->setText(lang.choose(zh(u8"\u5e94\u7528\u5f00\u5173"), QStringLiteral("Apply Switch")));
    m_purgeReadFc0Button->setText(lang.choose(zh(u8"\u8bfb\u53d6 FC=0 \u72b6\u6001"), QStringLiteral("Read FC=0 Status")));
    m_purgeReadFc1Button->setText(lang.choose(zh(u8"\u8bfb\u53d6 FC=1 \u4f20\u611f\u5668"), QStringLiteral("Read FC=1 Sensors")));
    m_purgeReadFc2Button->setText(lang.choose(zh(u8"\u8bfb\u53d6 FC=2 \u914d\u7f6e"), QStringLiteral("Read FC=2 Config")));
    m_purgeReadFc3Button->setText(lang.choose(zh(u8"\u8bfb\u53d6 FC=3 \u79f0\u91cd"), QStringLiteral("Read FC=3 Weigh")));
    m_purgeWeighTareStableButton->setText(lang.choose(zh(u8"\u53bb\u76ae(\u7a33\u5b9a)"), QStringLiteral("Tare Stable")));
    m_purgeWeighTareImmediateButton->setText(lang.choose(zh(u8"\u53bb\u76ae(\u7acb\u5373)"), QStringLiteral("Tare Immediate")));
    m_purgeWeighTareClearButton->setText(lang.choose(zh(u8"\u6e05\u9664\u53bb\u76ae"), QStringLiteral("Clear Tare")));
    m_purgeWeighZeroStableButton->setText(lang.choose(zh(u8"\u7f6e\u96f6(\u7a33\u5b9a)"), QStringLiteral("Zero Stable")));
    m_purgeWeighZeroImmediateButton->setText(lang.choose(zh(u8"\u7f6e\u96f6(\u7acb\u5373)"), QStringLiteral("Zero Immediate")));
    m_purgeWeighCalStartButton->setText(lang.choose(zh(u8"\u5f00\u59cb\u6821\u51c6"), QStringLiteral("Start Calibration")));
    m_purgeAutoReadToggleButton->setText(m_purgeAutoReadToggleButton->isChecked() ? QStringLiteral("ON") : QStringLiteral("OFF"));
    m_purgeAutoReadLabel->setText(lang.choose(zh(u8"\u5468\u671f(s)"), QStringLiteral("Interval (s)")));
    m_purgeGasTypeLabel->setText(QStringLiteral("GAS_TYPE"));
    m_purgeGasTypeWriteButton->setText(writeText);

    const int previousGasTypeValue = m_purgeGasTypeCombo->currentData().toInt();
    m_purgeGasTypeCombo->clear();
    m_purgeGasTypeCombo->addItem(QStringLiteral("N2 (0)"), 0);
    m_purgeGasTypeCombo->addItem(QStringLiteral("XCDA (1)"), 1);
    const int gasTypeIndex = m_purgeGasTypeCombo->findData(previousGasTypeValue == 1 ? 1 : 0);
    m_purgeGasTypeCombo->setCurrentIndex(gasTypeIndex >= 0 ? gasTypeIndex : 0);

    const int previousValue = m_e84ModeCombo->currentData().toInt();
    m_e84ModeCombo->clear();
    m_e84ModeCombo->addItem(lang.choose(zh(u8"\u624b\u52a8 (0)"), QStringLiteral("Manual (0)")), 0);
    m_e84ModeCombo->addItem(lang.choose(zh(u8"\u81ea\u52a8 (1)"), QStringLiteral("Auto (1)")), 1);
    const int e84Index = m_e84ModeCombo->findData(previousValue == 0 ? 0 : 1);
    m_e84ModeCombo->setCurrentIndex(e84Index >= 0 ? e84Index : 0);

    m_localPresetLabel->setText(lang.choose(zh(u8"\u53c2\u6570\u5feb\u7167"), QStringLiteral("Parameter Snapshot")));
    m_savePresetButton->setText(lang.choose(zh(u8"\u4fdd\u5b58\u9884\u8bbe"), QStringLiteral("Save Preset")));
    m_loadPresetButton->setText(lang.choose(zh(u8"\u52a0\u8f7d\u9884\u8bbe"), QStringLiteral("Load Preset")));
    m_exportPresetButton->setText(lang.choose(zh(u8"\u5bfc\u51fa\u6587\u4ef6"), QStringLiteral("Export File")));
    m_importPresetButton->setText(lang.choose(zh(u8"\u5bfc\u5165\u6587\u4ef6"), QStringLiteral("Import File")));

    loadLocalPreset();
}

void ConfigPage::setState(const DeviceState &state)
{
    // 串口断开后主动停止 Purge 定时读取，避免界面保留过期的开启状态。
    if (!state.connected && m_purgeAutoReadToggleButton != nullptr && m_purgeAutoReadToggleButton->isChecked()) {
        m_purgeAutoReadToggleButton->setChecked(false);
        m_purgeAutoReadTimer.stop();
    }

    // 参数页允许本地写入后立即刷新，所以这里不再做“payload 是否变化”的硬门限，
    // 统一按当前状态对象回填页面。
    m_lastConfigCorePayload = state.lastConfigCorePayload;
    m_lastConfigAdvancedPayload = state.lastConfigAdvancedPayload;
    m_lastConfigNetworkPayload = state.lastConfigNetworkPayload;
    m_lastPurgeReadPayload = state.lastPurgeReadPayload;
    m_lastE84ModeKnown = state.e84ModeKnown;
    m_lastE84Mode = state.e84Mode;
    m_lastPurgeEnableKnown = state.purgeEnableKnown;
    m_lastPurgeEnabled = state.purgeEnabled;
    applyDeviceValues(state);
}

void ConfigPage::requestAllPurgeData()
{
    // 自动读取场景只轮询 FC=1 传感器数据，避免不必要地打扰状态和配置通道。
    emit requestPurgeDataClicked(1);
}

void ConfigPage::updatePurgeAutoReadTimer()
{
    if (!m_purgeAutoReadToggleButton->isChecked()) {
        m_purgeAutoReadTimer.stop();
        return;
    }

    bool ok = false;
    const int intervalSeconds = m_purgeAutoReadIntervalEdit->text().toInt(&ok);
    if (!ok || intervalSeconds <= 0) {
        m_purgeAutoReadTimer.stop();
        return;
    }

    // 开启或修改周期后先立即读一轮，再进入后续循环。
    m_purgeAutoReadTimer.start(intervalSeconds * 1000);
    requestAllPurgeData();
}

qint32 ConfigPage::readValue(QLineEdit *edit, NumericValueMode valueMode, bool *ok)
{
    // 不同参数支持不同输入模式：
    // Integer 直接转整数；Decimal2 统一按“实际值 * 100”写给设备；
    // 称重界面按 g 输入，协议仍要求 0.0001kg 原始单位，因此按 g * 10 写入。
    if (ok != nullptr) {
        *ok = false;
    }

    const QString text = edit->text().trimmed();
    if (valueMode == NumericValueMode::Integer) {
        bool intOk = false;
        const qint32 value = text.toInt(&intOk);
        if (ok != nullptr) {
            *ok = intOk;
        }
        return value;
    }

    bool doubleOk = false;
    const double value = text.toDouble(&doubleOk);
    if (!doubleOk) {
        return 0;
    }

    const double scale =
        valueMode == NumericValueMode::UnsignedDecimal4
            ? 10000.0
            : (valueMode == NumericValueMode::UnsignedWeightGram ? 10.0 : 100.0);
    const qint32 scaledValue = qRound(value * scale);
    if (valueMode == NumericValueMode::UnsignedDecimal2 && scaledValue < 0) {
        return 0;
    }
    if ((valueMode == NumericValueMode::UnsignedDecimal4 ||
         valueMode == NumericValueMode::UnsignedWeightGram) &&
        scaledValue < 0) {
        return 0;
    }

    if (ok != nullptr) {
        *ok = true;
    }
    return scaledValue;
}

QByteArray ConfigPage::parseByteSequence(const QString &text, bool *ok)
{
    QString normalized = text.trimmed();
    normalized.replace(',', '.');
    normalized.replace(';', '.');
    normalized.replace(' ', '.');

    const QStringList parts = normalized.split('.', Qt::SkipEmptyParts);
    if (parts.size() != 4) {
        if (ok != nullptr) {
            *ok = false;
        }
        return {};
    }

    QByteArray bytes;
    bytes.reserve(4);
    for (const QString &part : parts) {
        bool partOk = false;
        const int value = part.toInt(&partOk);
        if (!partOk || value < 0 || value > 255) {
            if (ok != nullptr) {
                *ok = false;
            }
            return {};
        }
        bytes.append(static_cast<char>(value));
    }

    if (ok != nullptr) {
        *ok = true;
    }
    return bytes;
}

void ConfigPage::applyDeviceValues(const DeviceState &state)
{
    // 统一按 key 把设备状态回填到所有输入框/只读框，避免页面自己维护重复状态。
    for (auto &entry : m_numericEntries) {
        const auto valueIt = state.configValues.constFind(entry.key);
        if (valueIt != state.configValues.cend()) {
            entry.editWidget->setText(*valueIt);
        }
    }

    for (auto &entry : m_bytesEntries) {
        const auto valueIt = state.configValues.constFind(entry.key);
        if (valueIt != state.configValues.cend()) {
            entry.editWidget->setText(*valueIt);
        }
    }

    for (auto &entry : m_readOnlyEntries) {
        const auto valueIt = state.configValues.constFind(entry.key);
        if (valueIt != state.configValues.cend()) {
            entry.valueWidget->setText(*valueIt);
        }
    }

    if (state.e84ModeKnown) {
        const int index = m_e84ModeCombo->findData(state.e84Mode == 0 ? 0 : 1);
        if (index >= 0) {
            m_e84ModeCombo->setCurrentIndex(index);
        }
    }

    if (state.purgeEnableKnown) {
        m_purgeEnableCheck->setChecked(state.purgeEnabled);
    }

    const auto tagRfIt = state.configValues.constFind(QStringLiteral("sensor_tag_rf_mode"));
    if (tagRfIt != state.configValues.cend()) {
        const bool rfSelected =
            *tagRfIt == QStringLiteral("1") ||
            tagRfIt->compare(QStringLiteral("RF"), Qt::CaseInsensitive) == 0;
        const int index = m_tagRfCombo->findData(rfSelected ? 1 : 0);
        if (index >= 0) {
            m_tagRfCombo->setCurrentIndex(index);
        }
    }

    const auto purgeGasTypeIt = state.configValues.constFind(QStringLiteral("purge_gas_type"));
    if (purgeGasTypeIt != state.configValues.cend()) {
        const bool xCdaSelected =
            *purgeGasTypeIt == QStringLiteral("1") ||
            purgeGasTypeIt->compare(QStringLiteral("XCDA"), Qt::CaseInsensitive) == 0;
        const int index = m_purgeGasTypeCombo->findData(xCdaSelected ? 1 : 0);
        if (index >= 0) {
            m_purgeGasTypeCombo->setCurrentIndex(index);
        }
    }
}

void ConfigPage::addNumericConfigRow(
    QVBoxLayout *layout,
    const QString &key,
    const QString &label,
    qint32 serial,
    qint32 parameterId,
    const QString &summary,
    NumericValueMode valueMode)
{
    // 数值参数行统一封装成“标签 + 输入框 + 写入按钮”，便于后续继续扩展参数。
    NumericConfigEntry entry;
    entry.key = key;
    entry.label = label;
    entry.summary = summary;
    entry.serial = serial;
    entry.parameterId = parameterId;
    entry.valueMode = valueMode;

    auto *rowWidget = new QWidget(layout->parentWidget());
    auto *rowLayout = new QHBoxLayout(rowWidget);
    rowLayout->setContentsMargins(0, 0, 0, 0);

    entry.labelWidget = new QLabel(rowWidget);
    entry.editWidget = new QLineEdit(rowWidget);
    if (valueMode == NumericValueMode::Integer) {
        entry.editWidget->setValidator(new QIntValidator(-2147483647, 2147483647, entry.editWidget));
    } else {
        const QString pattern =
            valueMode == NumericValueMode::SignedDecimal2
                ? QStringLiteral("-?\\d{0,8}(\\.\\d{0,2})?")
                : (valueMode == NumericValueMode::UnsignedDecimal4
                       ? QStringLiteral("\\d{0,8}(\\.\\d{0,4})?")
                       : (valueMode == NumericValueMode::UnsignedWeightGram
                              ? QStringLiteral("\\d{0,8}(\\.\\d{0,1})?")
                              : QStringLiteral("\\d{0,8}(\\.\\d{0,2})?")));
        entry.editWidget->setValidator(new QRegularExpressionValidator(QRegularExpression(pattern), entry.editWidget));
    }
    entry.writeButton = new QPushButton(rowWidget);

    rowLayout->addWidget(entry.labelWidget, 1);
    rowLayout->addWidget(entry.editWidget, 1);
    rowLayout->addWidget(entry.writeButton);
    layout->addWidget(rowWidget);

    connect(entry.writeButton, &QPushButton::clicked, this, [this, key, summary]() {
        for (const auto &item : m_numericEntries) {
            if (item.key == key) {
                bool ok = false;
                const qint32 value = readValue(item.editWidget, item.valueMode, &ok);
                if (!ok) {
                    return;
                }
                if (item.serial < 0) {
                    // serial < 0 表示这是 Purge 参数，走单独协议。
                    emit writePurgeParameterClicked(item.parameterId, value, summary);
                } else {
                    emit writeInt32ParameterClicked(item.serial, item.parameterId, value, summary);
                }
                return;
            }
        }
    });

    m_numericEntries.append(entry);
}

void ConfigPage::addBytesConfigRow(
    QVBoxLayout *layout,
    const QString &key,
    const QString &label,
    qint32 serial,
    qint32 parameterId,
    const QString &summary,
    const QString &placeholder)
{
    BytesConfigEntry entry;
    entry.key = key;
    entry.label = label;
    entry.summary = summary;
    entry.serial = serial;
    entry.parameterId = parameterId;

    auto *rowWidget = new QWidget(layout->parentWidget());
    auto *rowLayout = new QHBoxLayout(rowWidget);
    rowLayout->setContentsMargins(0, 0, 0, 0);

    entry.labelWidget = new QLabel(rowWidget);
    entry.editWidget = new QLineEdit(rowWidget);
    entry.editWidget->setPlaceholderText(placeholder);
    entry.writeButton = new QPushButton(rowWidget);

    rowLayout->addWidget(entry.labelWidget, 1);
    rowLayout->addWidget(entry.editWidget, 1);
    rowLayout->addWidget(entry.writeButton);
    layout->addWidget(rowWidget);

    connect(entry.writeButton, &QPushButton::clicked, this, [this, key, summary]() {
        for (const auto &item : m_bytesEntries) {
            if (item.key == key) {
                bool ok = false;
                const QByteArray valueBytes = parseByteSequence(item.editWidget->text(), &ok);
                if (ok) {
                    emit writeBytesParameterClicked(item.serial, item.parameterId, valueBytes, summary);
                }
                return;
            }
        }
    });

    m_bytesEntries.append(entry);
}

void ConfigPage::addReadOnlyConfigRow(
    QVBoxLayout *layout,
    const QString &key,
    const QString &label,
    const QString &placeholder)
{
    ReadOnlyConfigEntry entry;
    entry.key = key;
    entry.label = label;

    auto *rowWidget = new QWidget(layout->parentWidget());
    auto *rowLayout = new QHBoxLayout(rowWidget);
    rowLayout->setContentsMargins(0, 0, 0, 0);

    entry.labelWidget = new QLabel(rowWidget);
    entry.valueWidget = new QLineEdit(rowWidget);
    entry.valueWidget->setReadOnly(true);
    entry.valueWidget->setPlaceholderText(placeholder);

    rowLayout->addWidget(entry.labelWidget, 1);
    rowLayout->addWidget(entry.valueWidget, 1);
    layout->addWidget(rowWidget);

    m_readOnlyEntries.append(entry);
}

void ConfigPage::loadLocalPreset()
{
    // 这里保存的是“本地上次编辑的参数快照”，不是设备实时值。
    QSettings settings;
    settings.beginGroup(QStringLiteral("config_page"));

    for (auto &entry : m_numericEntries) {
        entry.editWidget->setText(settings.value(entry.key, QString()).toString());
    }

    for (auto &entry : m_bytesEntries) {
        entry.editWidget->setText(settings.value(entry.key, entry.editWidget->placeholderText()).toString());
    }

    const int e84Mode = settings.value(QStringLiteral("e84_mode"), 0).toInt();
    const int index = m_e84ModeCombo->findData(e84Mode == 0 ? 0 : 1);
    m_e84ModeCombo->setCurrentIndex(index >= 0 ? index : 0);
    const int purgeGasType = settings.value(QStringLiteral("purge_gas_type"), 0).toInt();
    const int gasTypeIndex = m_purgeGasTypeCombo->findData(purgeGasType == 1 ? 1 : 0);
    m_purgeGasTypeCombo->setCurrentIndex(gasTypeIndex >= 0 ? gasTypeIndex : 0);
    const int tagRfMode = settings.value(QStringLiteral("sensor_tag_rf_mode"), 0).toInt();
    const int tagRfIndex = m_tagRfCombo->findData(tagRfMode == 1 ? 1 : 0);
    m_tagRfCombo->setCurrentIndex(tagRfIndex >= 0 ? tagRfIndex : 0);
    settings.endGroup();
}

void ConfigPage::saveLocalPreset() const
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("config_page"));

    for (const auto &entry : m_numericEntries) {
        settings.setValue(entry.key, entry.editWidget->text());
    }

    for (const auto &entry : m_bytesEntries) {
        settings.setValue(entry.key, entry.editWidget->text());
    }

    settings.setValue(QStringLiteral("e84_mode"), m_e84ModeCombo->currentData().toInt());
    settings.setValue(QStringLiteral("purge_gas_type"), m_purgeGasTypeCombo->currentData().toInt());
    settings.setValue(QStringLiteral("sensor_tag_rf_mode"), m_tagRfCombo->currentData().toInt());
    settings.endGroup();
}

void ConfigPage::importPresetFile()
{
    // 导入 JSON 只改页面输入值，不会自动下发到设备，避免误动作。
    auto &lang = LanguageManager::instance();
    const QString path = QFileDialog::getOpenFileName(
        this,
        lang.choose(zh(u8"\u5bfc\u5165\u9884\u8bbe"), QStringLiteral("Import Preset")),
        QString(),
        QStringLiteral("JSON Files (*.json)"));

    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject()) {
        return;
    }

    const QJsonObject object = document.object();
    for (auto &entry : m_numericEntries) {
        entry.editWidget->setText(object.value(entry.key).toString(entry.editWidget->text()));
    }

    for (auto &entry : m_bytesEntries) {
        entry.editWidget->setText(object.value(entry.key).toString(entry.editWidget->text()));
    }

    if (object.contains(QStringLiteral("e84_mode"))) {
        const int e84Mode = object.value(QStringLiteral("e84_mode")).toInt(0);
        const int index = m_e84ModeCombo->findData(e84Mode == 0 ? 0 : 1);
        if (index >= 0) {
            m_e84ModeCombo->setCurrentIndex(index);
        }
    }

    if (object.contains(QStringLiteral("purge_gas_type"))) {
        const int purgeGasType = object.value(QStringLiteral("purge_gas_type")).toInt(0);
        const int gasTypeIndex = m_purgeGasTypeCombo->findData(purgeGasType == 1 ? 1 : 0);
        if (gasTypeIndex >= 0) {
            m_purgeGasTypeCombo->setCurrentIndex(gasTypeIndex);
        }
    }

    if (object.contains(QStringLiteral("sensor_tag_rf_mode"))) {
        const int tagRfMode = object.value(QStringLiteral("sensor_tag_rf_mode")).toInt(0);
        const int tagRfIndex = m_tagRfCombo->findData(tagRfMode == 1 ? 1 : 0);
        if (tagRfIndex >= 0) {
            m_tagRfCombo->setCurrentIndex(tagRfIndex);
        }
    }

    saveLocalPreset();
}

void ConfigPage::exportPresetFile()
{
    // 导出的是当前页面中的参数快照，便于不同机台之间复用配置。
    auto &lang = LanguageManager::instance();
    const QString path = QFileDialog::getSaveFileName(
        this,
        lang.choose(zh(u8"\u5bfc\u51fa\u9884\u8bbe"), QStringLiteral("Export Preset")),
        QStringLiteral("teachmachine_preset.json"),
        QStringLiteral("JSON Files (*.json)"));

    if (path.isEmpty()) {
        return;
    }

    QJsonObject object;
    for (const auto &entry : m_numericEntries) {
        object.insert(entry.key, entry.editWidget->text());
    }

    for (const auto &entry : m_bytesEntries) {
        object.insert(entry.key, entry.editWidget->text());
    }

    object.insert(QStringLiteral("e84_mode"), m_e84ModeCombo->currentData().toInt());
    object.insert(QStringLiteral("purge_gas_type"), m_purgeGasTypeCombo->currentData().toInt());
    object.insert(QStringLiteral("sensor_tag_rf_mode"), m_tagRfCombo->currentData().toInt());

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return;
    }

    file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
}
