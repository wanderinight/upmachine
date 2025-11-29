#pragma once

#include <cstdint>

namespace ModbusAddress
{
    // 线圈写值
    constexpr bool CoilOn = true;
    constexpr bool CoilOff = false;

    namespace MZone
    {
        // ================== 手动启停 / 互锁控制（BOOL 写） ==================
        constexpr uint16_t LeftCenterForwardStart = 10;   // 左侧居中正启
        constexpr uint16_t LeftCenterReverseStart = 11;   // 左侧居中反启
        constexpr uint16_t LeftCenterForwardStop = 12;    // 左侧居中正停
        constexpr uint16_t RightCenterForwardStart = 13;  // 右侧居中正启
        constexpr uint16_t RightCenterReverseStart = 14;  // 右侧居中反启
        constexpr uint16_t RightCenterForwardStop = 15;   // 右侧居中正停
        constexpr uint16_t FeedInOnHmi = 16;              // 进料开 HMI
        constexpr uint16_t FeedInOffHmi = 17;             // 进料关 HMI
        constexpr uint16_t EmergencyStop = 18;            // 急停
        constexpr uint16_t ThicknessRecipJogPositive = 19; // 测厚往复正向点动
        constexpr uint16_t ThicknessRecipJogNegative = 20; // 测厚往复反向点动
        constexpr uint16_t DiameterHardnessJogPositive = 21; // 直径硬度正向点动
        constexpr uint16_t DiameterHardnessJogNegative = 22; // 直径硬度反向点动
        constexpr uint16_t WeighWheelJogPositive = 23;    // 称重拨轮正向点动
        constexpr uint16_t WeighWheelJogNegative = 24;    // 称重拨轮反向点动
        constexpr uint16_t ThicknessWheelJogPositive = 25; // 测厚拨轮正向点动
        constexpr uint16_t ThicknessWheelJogNegative = 26; // 测厚拨轮反向点动
        constexpr uint16_t WasteBoxJogPositive = 27;      // 废料盒正向点动
        constexpr uint16_t WasteBoxJogNegative = 28;      // 废料盒反向点动
        constexpr uint16_t ThicknessRecipJogPositiveAlt = 29; // 测厚往复正向点动（备用）
        constexpr uint16_t ThicknessRecipJogNegativeAlt = 30; // 测厚往复反向点动（备用）
        constexpr uint16_t ServoFaultReset = 31;          // 伺服故障复位
        constexpr uint16_t ThicknessRecipHomeConfirm = 32; // 测厚往复回原点确认按钮
        constexpr uint16_t DiameterHardnessHomeConfirm = 33; // 直径硬度回原点确认按钮
        constexpr uint16_t WeighWheelHomeConfirm = 34;    // 称重拨轮回原点按钮
        constexpr uint16_t ThicknessWheelHomeConfirm = 35; // 测厚拨轮回原点按钮
        constexpr uint16_t WasteBoxHomeConfirm = 36;      // 废料盒回原点按钮
        constexpr uint16_t RoundVibrationManualToggle = 37; // 圆形振动盘手动启停
        constexpr uint16_t LinearVibrationManualToggle = 38; // 直线振动盘手动启停
        constexpr uint16_t ThicknessRecipHomeButton = 39; // 测厚往复回原点按钮
        constexpr uint16_t DiameterHardnessHomeButton = 40; // 直径硬度回原点按钮
        constexpr uint16_t AutoRunStart = 111;            // 启动
        constexpr uint16_t AutoRunStop = 112;             // 停止


        constexpr uint16_t UpperComputerPulseSignal = 201; // 上位机脉冲信号
        constexpr uint16_t LowerComputerPulseSignal = 202; // 下位机脉冲信号

        // ================== 状态检测（BOOL 读） ==================
        constexpr uint16_t ThicknessRecipZeroed = 50;     // 测厚往复归零 auto
        constexpr uint16_t DiameterHardnessZeroed = 51;   // 直径硬度归零 auto
        constexpr uint16_t WeighWheelZeroed = 52;         // 称重拨轮归零 auto
        constexpr uint16_t ThicknessWheelZeroed = 53;     // 测厚拨轮归零 auto
        constexpr uint16_t WasteBoxZeroed = 54;           // 废料盒归零 auto
        constexpr uint16_t ThicknessRecipMotorFault = 100; // 测厚往复电机故障
        constexpr uint16_t DiameterHardnessMotorFault = 101; // 直径硬度电机故障
        constexpr uint16_t WeighWheelMotorFault = 102;    // 称重拨轮电机故障
        constexpr uint16_t ThicknessWheelMotorFault = 103; // 测厚拨轮电机故障
        constexpr uint16_t WasteBoxMotorFault = 104;      // 废料盒电机故障
        constexpr uint16_t AutoRunning = 110;             // 自动运行中
        constexpr uint16_t ThicknessRecipMotorEnabled = 120; // 测厚往复电机已使能
        constexpr uint16_t DiameterHardnessMotorEnabled = 121; // 直径硬度电机已使能
        constexpr uint16_t WeighWheelMotorEnabled = 122;  // 称重拨轮电机已使能
        constexpr uint16_t ThicknessWheelMotorEnabled = 123; // 测厚拨轮电机已使能
        constexpr uint16_t WasteBoxMotorEnabled = 124;    // 废料盒电机已使能
        constexpr uint16_t ThicknessRecipPositionReached = 125; // 测厚往复电机位置到达
        constexpr uint16_t DiameterHardnessPositionReached = 126; // 直径硬度电机位置到达
        constexpr uint16_t WeighWheelPositionReached = 127; // 称重拨轮电机位置到达
        constexpr uint16_t ThicknessWheelPositionReached = 128; // 测厚拨轮电机位置到达
        constexpr uint16_t WasteBoxPositionReached = 129;  // 废料盒电机位置到达
        constexpr uint16_t ThicknessRecipHomeDone = 130;   // 测厚往复原点回归完成
        constexpr uint16_t DiameterHardnessHomeDone = 131; // 直径硬度原点回归完成
        constexpr uint16_t WeighWheelHomeDone = 132;       // 称重拨轮原点回归完成
        constexpr uint16_t ThicknessWheelHomeDone = 133;   // 测厚拨轮原点回归完成
        constexpr uint16_t WasteBoxHomeDone = 134;         // 废料盒原点回归完成
    }

    namespace DZone
    {
        // ================== 实时状态与测量（读） ==================
        constexpr uint16_t VibratorState = 7;             // D7 INT：振动盘状态（显示值）
        constexpr uint16_t CurrentWeight = 10;            // D10 REAL：当前重量（显示值）
        constexpr uint16_t CurrentHardnessDInt = 12;      // D12 DINT：当前硬度DI（显示值）
        constexpr uint16_t CurrentHardnessReal = 14;      // D14 REAL：当前硬度REAL（显示值）
        constexpr uint16_t HardnessSampleReal = 16;       // D16 REAL：硬度采样值（显示值）
        constexpr uint16_t HardnessCompareReal = 18;      // D18 REAL：硬度比较值（显示值）
        constexpr uint16_t ThicknessServoSpeed = 20;      // D20 REAL：测厚伺服当前速度（显示值）
        constexpr uint16_t ThicknessServoTorque = 22;     // D22 REAL：测厚伺服当前力矩（显示值）
        constexpr uint16_t ThicknessServoPosition = 24;   // D24 REAL：测厚伺服当前位置（显示值）
        constexpr uint16_t ThicknessServoFaultCode = 26;  // D26 INT：测厚伺服故障代码（显示值）
        constexpr uint16_t DiameterServoSpeed = 28;       // D28 REAL：直径硬度伺服当前速度（显示值）
        constexpr uint16_t DiameterServoTorque = 30;      // D30 REAL：直径硬度伺服当前力矩（显示值）
        constexpr uint16_t DiameterServoPosition = 32;    // D32 REAL：直径硬度伺服当前位置（显示值）
        constexpr uint16_t DiameterServoFaultCode = 34;   // D34 INT：直径硬度伺服故障代码（显示值）
        constexpr uint16_t WeighServoSpeed = 36;          // D36 REAL：称重拨轮伺服当前速度（显示值）
        constexpr uint16_t WeighServoTorque = 38;         // D38 REAL：称重拨轮伺服当前力矩（显示值）
        constexpr uint16_t WeighServoPosition = 40;       // D40 REAL：称重拨轮伺服当前位置（显示值）
        constexpr uint16_t WeighServoFaultCode = 42;      // D42 INT：称重拨轮伺服故障代码（显示值）
        constexpr uint16_t ThicknessWheelServoSpeed = 44; // D44 REAL：测厚拨轮伺服当前速度（显示值）
        constexpr uint16_t ThicknessWheelServoTorque = 46;// D46 REAL：测厚拨轮伺服当前力矩（显示值）
        constexpr uint16_t ThicknessWheelServoPosition = 48; // D48 REAL：测厚拨轮伺服当前位置（显示值）
        constexpr uint16_t ThicknessWheelServoFaultCode = 50; // D50 INT：测厚拨轮伺服故障代码（显示值）
        constexpr uint16_t WasteBoxServoSpeed = 52;       // D52 REAL：废料盒伺服当前速度（显示值）
        constexpr uint16_t WasteBoxServoTorque = 54;      // D54 REAL：废料盒伺服当前力矩（显示值）
        constexpr uint16_t WasteBoxServoPosition = 56;    // D56 REAL：废料盒伺服当前位置（显示值）
        constexpr uint16_t WasteBoxServoFaultCode = 58;   // D58 INT：废料盒伺服故障代码（显示值）
        constexpr uint16_t ThicknessServoSamplePos = 60;  // D60 REAL：测厚伺服位置采样值（显示值）
        constexpr uint16_t ThicknessServoComparePos = 62; // D62 REAL：测厚伺服位置比较值（显示值）
        constexpr uint16_t DiameterServoSamplePos = 64;   // D64 REAL：直径硬度伺服位置采样值（显示值）
        constexpr uint16_t DiameterServoComparePos = 66;  // D66 REAL：直径硬度伺服位置比较值（显示值）
        constexpr uint16_t HardnessMeasuredValue = 68;    // D68 REAL：硬度测量值（显示值）
        constexpr uint16_t HardnessMax = 70;              // D70 REAL：YDMAX(最大测量硬度)（显示值）

        // ================== 振动盘 / 输送单元设定（写） ==================
        constexpr uint16_t RoundVibratorWorkFreq = 1002;  // D1002 INT：圆形振动盘工作设定频率（设定值）
        constexpr uint16_t RoundVibratorWorkVolt = 1003;  // D1003 INT：圆形振动盘工作设定电压（设定值）
        constexpr uint16_t RoundVibratorPurgeFreq = 1004; // D1004 INT：圆形振动盘排空设定频率（设定值）
        constexpr uint16_t RoundVibratorPurgeVolt = 1005; // D1005 INT：圆形振动盘排空设定电压（设定值）
        constexpr uint16_t LinearVibratorWorkFreq = 1006; // D1006 INT：直线振动盘工作设定频率（设定值）
        constexpr uint16_t LinearVibratorWorkVolt = 1007; // D1007 INT：直线振动盘工作设定电压（设定值）
        constexpr uint16_t RoundVibratorManualFreq = 1008;// D1008 INT：圆形振动盘手动设定频率（设定值）
        constexpr uint16_t RoundVibratorManualVolt = 1009;// D1009 INT：圆形振动盘手动设定电压（设定值）
        constexpr uint16_t LinearVibratorManualFreq = 1010;// D1010 INT：直线振动盘手动设定频率（设定值）
        constexpr uint16_t LinearVibratorManualVolt = 1011;// D1011 INT：直线振动盘手动设定电压（设定值）

        // ================== 点动参数（写） ==================
        constexpr uint16_t ThicknessRecipSetSpeed = 1020; // D1020 DINT：测厚往复点动设定.set-speed（设定值）
        constexpr uint16_t ThicknessRecipSetAcc = 1022;   // D1022 DINT：测厚往复点动设定.set-acc（设定值）
        constexpr uint16_t ThicknessRecipSetDec = 1024;   // D1024 DINT：测厚往复点动设定.set-dec（设定值）
        constexpr uint16_t DiameterHardnessSetSpeed = 1026; // D1026 DINT：直径硬度点动设定.set-speed（设定值）
        constexpr uint16_t DiameterHardnessSetAcc = 1028; // D1028 DINT：直径硬度点动设定.set-acc（设定值）
        constexpr uint16_t DiameterHardnessSetDec = 1030; // D1030 DINT：直径硬度点动设定.set-dec（设定值）
        constexpr uint16_t WeighWheelSetSpeed = 1032;     // D1032 DINT：称重拨轮点动设定.set-speed（设定值）
        constexpr uint16_t WeighWheelSetAcc = 1034;       // D1034 DINT：称重拨轮点动设定.set-acc（设定值）
        constexpr uint16_t WeighWheelSetDec = 1036;       // D1036 DINT：称重拨轮点动设定.set-dec（设定值）
        constexpr uint16_t ThicknessWheelSetSpeed = 1038; // D1038 DINT：测厚拨轮点动设定.set-speed（设定值）
        constexpr uint16_t ThicknessWheelSetAcc = 1040;   // D1040 DINT：测厚拨轮点动设定.set-acc（设定值）
        constexpr uint16_t ThicknessWheelSetDec = 1042;   // D1042 DINT：测厚拨轮点动设定.set-dec（设定值）
        constexpr uint16_t WasteWheelSetSpeed = 1044;     // D1044 DINT：废料盘拨轮点动设定.set-speed（设定值）
        constexpr uint16_t WasteWheelSetAcc = 1046;       // D1046 DINT：废料盘拨轮点动设定.set-acc（设定值）
        constexpr uint16_t WasteWheelSetDec = 1048;       // D1048 DINT：废料盘拨轮点动设定.set-dec（设定值）

        // ================== 工位与最终数据（读） ==================
        constexpr uint16_t Station0Id = 1060;             // D1060 DINT：工位[0].编号（显示值）
        constexpr uint16_t Station0Weight = 1062;         // D1062 REAL：工位[0].重量（显示值）
        constexpr uint16_t Station0Thickness = 1064;      // D1064 REAL：工位[0].厚度（显示值）
        constexpr uint16_t Station0Diameter = 1066;       // D1066 REAL：工位[0].直径（显示值）
        constexpr uint16_t Station0Hardness = 1068;       // D1068 REAL：工位[0].硬度（显示值）
        constexpr uint16_t Station1Id = 1070;             // D1070 DINT：工位[1].编号（显示值）
        constexpr uint16_t Station1Weight = 1072;         // D1072 REAL：工位[1].重量（显示值）
        constexpr uint16_t Station1Thickness = 1074;      // D1074 REAL：工位[1].厚度（显示值）
        constexpr uint16_t Station1Diameter = 1076;       // D1076 REAL：工位[1].直径（显示值）
        constexpr uint16_t Station1Hardness = 1078;       // D1078 REAL：工位[1].硬度（显示值）
        constexpr uint16_t Station2Id = 1080;             // D1080 DINT：工位[2].编号（显示值）
        constexpr uint16_t Station2Weight = 1082;         // D1082 REAL：工位[2].重量（显示值）
        constexpr uint16_t Station2Thickness = 1084;      // D1084 REAL：工位[2].厚度（显示值）
        constexpr uint16_t Station2Diameter = 1086;       // D1086 REAL：工位[2].直径（显示值）
        constexpr uint16_t Station2Hardness = 1088;       // D1088 REAL：工位[2].硬度（显示值）
        constexpr uint16_t Station3Id = 1090;             // D1090 DINT：工位[3].编号（显示值）
        constexpr uint16_t Station3Weight = 1092;         // D1092 REAL：工位[3].重量（显示值）
        constexpr uint16_t Station3Thickness = 1094;      // D1094 REAL：工位[3].厚度（显示值）
        constexpr uint16_t Station3Diameter = 1096;       // D1096 REAL：工位[3].直径（显示值）
        constexpr uint16_t Station3Hardness = 1098;       // D1098 REAL：工位[3].硬度（显示值）
        constexpr uint16_t FinalDataId = 1100;            // D1100 DINT：最终数据.编号（显示值）
        constexpr uint16_t FinalDataWeight = 1102;        // D1102 REAL：最终数据.重量（显示值）
        constexpr uint16_t FinalDataThickness = 1104;     // D1104 REAL：最终数据.厚度（显示值）
        constexpr uint16_t FinalDataDiameter = 1106;      // D1106 REAL：最终数据.直径（显示值）
        constexpr uint16_t FinalDataHardness = 1108;      // D1108 REAL：最终数据.硬度（显示值）

        // ================== 称重拨轮定位/动作参数（写） ==================
        constexpr uint16_t WeighWheelLeftTarget = 1110;   // D1110 REAL：称重拨轮定位左.目标位置（设定值）
        constexpr uint16_t WeighWheelLeftSpeed = 1112;   // D1112 REAL：称重拨轮定位左.速度（设定值）
        constexpr uint16_t WeighWheelLeftAcc = 1114;     // D1114 REAL：称重拨轮定位左.加速度（设定值）
        constexpr uint16_t WeighWheelLeftDec = 1116;     // D1116 REAL：称重拨轮定位左.减速度（设定值）
        constexpr uint16_t WeighWheelRightTarget = 1118; // D1118 REAL：称重拨轮定位右.目标位置（设定值）
        constexpr uint16_t WeighWheelRightSpeed = 1120;   // D1120 REAL：称重拨轮定位右.速度（设定值）
        constexpr uint16_t WeighWheelRightAcc = 1122;    // D1122 REAL：称重拨轮定位右.加速度（设定值）
        constexpr uint16_t WeighWheelRightDec = 1124;    // D1124 REAL：称重拨轮定位右.减速度（设定值）
        constexpr uint16_t WeighWheelRejectLeftTarget = 1126; // D1126 REAL：称重拨轮剔除左.目标位置（设定值）
        constexpr uint16_t WeighWheelRejectLeftSpeed = 1128; // D1128 REAL：称重拨轮剔除左.速度（设定值）
        constexpr uint16_t WeighWheelRejectLeftAcc = 1130;   // D1130 REAL：称重拨轮剔除左.加速度（设定值）
        constexpr uint16_t WeighWheelRejectLeftDec = 1132;   // D1132 REAL：称重拨轮剔除左.减速度（设定值）
        constexpr uint16_t WeighWheelRejectRightTarget = 1134; // D1134 REAL：称重拨轮拨出右.目标位置（设定值）
        constexpr uint16_t WeighWheelRejectRightSpeed = 1136; // D1136 REAL：称重拨轮拨出右.速度（设定值）
        constexpr uint16_t WeighWheelRejectRightAcc = 1138;   // D1138 REAL：称重拨轮拨出右.加速度（设定值）
        constexpr uint16_t WeighWheelRejectRightDec = 1140;   // D1140 REAL：称重拨轮拨出右.减速度（设定值）
        constexpr uint16_t WeighWheelTabletEjectTarget = 1142; // D1142 REAL：称重拨轮药片拨出.目标位置（设定值）
        constexpr uint16_t WeighWheelTabletEjectSpeed = 1144; // D1144 REAL：称重拨轮药片拨出.速度（设定值）
        constexpr uint16_t WeighWheelTabletEjectAcc = 1146;   // D1146 REAL：称重拨轮药片拨出.加速度（设定值）
        constexpr uint16_t WeighWheelTabletEjectDec = 1148;   // D1148 REAL：称重拨轮药片拨出.减速度（设定值）
        constexpr uint16_t WeighWheelPanCleanLeftTarget = 1150; // D1150 REAL：称重拨轮称盘清扫左.目标位置（设定值）
        constexpr uint16_t WeighWheelPanCleanLeftSpeed = 1152; // D1152 REAL：称重拨轮称盘清扫左.速度（设定值）
        constexpr uint16_t WeighWheelPanCleanLeftAcc = 1154;   // D1154 REAL：称重拨轮称盘清扫左.加速度（设定值）
        constexpr uint16_t WeighWheelPanCleanLeftDec = 1156;   // D1156 REAL：称重拨轮称盘清扫左.减速度（设定值）
        constexpr uint16_t WeighWheelPanCleanRightTarget = 1158; // D1158 REAL：称重拨轮称盘清扫右.目标位置（设定值）
        constexpr uint16_t WeighWheelPanCleanRightSpeed = 1160; // D1160 REAL：称重拨轮称盘清扫右.速度（设定值）
        constexpr uint16_t WeighWheelPanCleanRightAcc = 1162;   // D1162 REAL：称重拨轮称盘清扫右.加速度（设定值）
        constexpr uint16_t WeighWheelPanCleanRightDec = 1164;   // D1164 REAL：称重拨轮称盘清扫右.减速度（设定值）
        constexpr uint16_t WeighWheelHomeTarget = 1166;  // D1166 REAL：称重拨轮回原始点.目标位置（设定值）
        constexpr uint16_t WeighWheelHomeSpeed = 1168;    // D1168 REAL：称重拨轮回原始点.速度（设定值）
        constexpr uint16_t WeighWheelHomeAcc = 1170;      // D1170 REAL：称重拨轮回原始点.加速度（设定值）
        constexpr uint16_t WeighWheelHomeDec = 1172;      // D1172 REAL：称重拨轮回原始点.减速度（设定值）
        constexpr uint16_t WeighWheelExecTarget = 1174;   // D1174 REAL：称重拨轮执行定位.目标位置（显示值）
        constexpr uint16_t WeighWheelExecSpeed = 1176;    // D1176 REAL：称重拨轮执行定位.速度（显示值）
        constexpr uint16_t WeighWheelExecAcc = 1178;      // D1178 REAL：称重拨轮执行定位.加速度（显示值）
        constexpr uint16_t WeighWheelExecDec = 1180;      // D1180 REAL：称重拨轮执行定位.减速度（显示值）

        // ================== 测厚拨轮 / 伺服动作参数（写） ==================
        constexpr uint16_t ThicknessWheelPushRightTarget = 1182; // D1182 REAL：测厚拨轮拨入右.目标位置（设定值）
        constexpr uint16_t ThicknessWheelPushRightSpeed = 1184; // D1184 REAL：测厚拨轮拨入右.速度（设定值）
        constexpr uint16_t ThicknessWheelPushRightAcc = 1186;   // D1186 REAL：测厚拨轮拨入右.加速度（设定值）
        constexpr uint16_t ThicknessWheelPushRightDec = 1188;   // D1188 REAL：测厚拨轮拨入右.减速度（设定值）
        constexpr uint16_t ThicknessWheelRotateLeftTarget = 1190; // D1190 REAL：测厚拨轮左转一个角度.目标位置（设定值）
        constexpr uint16_t ThicknessWheelRotateLeftSpeed = 1192; // D1192 REAL：测厚拨轮左转一个角度.速度（设定值）
        constexpr uint16_t ThicknessWheelRotateLeftAcc = 1194;   // D1194 REAL：测厚拨轮左转一个角度.加速度（设定值）
        constexpr uint16_t ThicknessWheelRotateLeftDec = 1196;   // D1196 REAL：测厚拨轮左转一个角度.减速度（设定值）
        constexpr uint16_t ThicknessWheelToHardnessTarget = 1198; // D1198 REAL：测厚拨轮拨往硬度检测位.目标位置（设定值）
        constexpr uint16_t ThicknessWheelToHardnessSpeed = 1200; // D1200 REAL：测厚拨轮拨往硬度检测位.速度（设定值）
        constexpr uint16_t ThicknessWheelToHardnessAcc = 1202;   // D1202 REAL：测厚拨轮拨往硬度检测位.加速度（设定值）
        constexpr uint16_t ThicknessWheelToHardnessDec = 1204;   // D1204 REAL：测厚拨轮拨往硬度检测位.减速度（设定值）
        constexpr uint16_t ThicknessWheelReturnHomeTarget = 1206; // D1206 REAL：测厚拨轮回原始点.目标位置（设定值）
        constexpr uint16_t ThicknessWheelReturnHomeSpeed = 1208; // D1208 REAL：测厚拨轮回原始点.速度（设定值）
        constexpr uint16_t ThicknessWheelReturnHomeAcc = 1210;   // D1210 REAL：测厚拨轮回原始点.加速度（设定值）
        constexpr uint16_t ThicknessWheelReturnHomeDec = 1212;   // D1212 REAL：测厚拨轮回原始点.减速度（设定值）
        constexpr uint16_t ThicknessWheelExecTarget = 1214;     // D1214 REAL：测厚拨轮执行定位.目标位置（显示值）
        constexpr uint16_t ThicknessWheelExecSpeed = 1216;      // D1216 REAL：测厚拨轮执行定位.速度（显示值）
        constexpr uint16_t ThicknessWheelExecAcc = 1218;        // D1218 REAL：测厚拨轮执行定位.加速度（显示值）
        constexpr uint16_t ThicknessWheelExecDec = 1220;        // D1220 REAL：测厚拨轮执行定位.减速度（显示值）

        // ================== 测厚伺服定位 / 硬度伺服控制（写） ==================
        constexpr uint16_t ThicknessServoInitTarget = 1222;     // D1222 REAL：测厚伺服初始位.目标位置（设定值）
        constexpr uint16_t ThicknessServoInitSpeed = 1224;     // D1224 REAL：测厚伺服初始位.速度（设定值）
        constexpr uint16_t ThicknessServoInitAcc = 1226;       // D1226 REAL：测厚伺服初始位.加速度（设定值）
        constexpr uint16_t ThicknessServoInitDec = 1228;       // D1228 REAL：测厚伺服初始位.减速度（设定值）
        constexpr uint16_t ThicknessServoExecTarget = 1230;     // D1230 REAL：测厚伺服执行定位.目标位置（显示值）
        constexpr uint16_t ThicknessServoExecSpeed = 1232;      // D1232 REAL：测厚伺服执行定位.速度（显示值）
        constexpr uint16_t ThicknessServoExecAcc = 1234;        // D1234 REAL：测厚伺服执行定位.加速度（显示值）
        constexpr uint16_t ThicknessServoExecDec = 1236;        // D1236 REAL：测厚伺服执行定位.减速度（显示值）
        constexpr uint16_t HardnessBackoffTarget = 1238;        // D1238 REAL：测硬度回退.目标位置（设定值）
        constexpr uint16_t HardnessBackoffSpeed = 1240;         // D1240 REAL：测硬度回退.速度（设定值）
        constexpr uint16_t HardnessBackoffAcc = 1242;           // D1242 REAL：测硬度回退.加速度（设定值）
        constexpr uint16_t HardnessBackoffDec = 1244;           // D1244 REAL：测硬度回退.减速度（设定值）
        constexpr uint16_t HardnessReturnInitTarget = 1246;     // D1246 REAL：测硬度回初始位.目标位置（设定值）
        constexpr uint16_t HardnessReturnInitSpeed = 1248;      // D1248 REAL：测硬度回初始位.速度（设定值）
        constexpr uint16_t HardnessReturnInitAcc = 1250;        // D1250 REAL：测硬度回初始位.加速度（设定值）
        constexpr uint16_t HardnessReturnInitDec = 1252;        // D1252 REAL：测硬度回初始位.减速度（设定值）
        constexpr uint16_t HardnessExecTarget = 1254;           // D1254 REAL：测硬度定位执行.目标位置（显示值）
        constexpr uint16_t HardnessExecSpeed = 1256;            // D1256 REAL：测硬度定位执行.速度（显示值）
        constexpr uint16_t HardnessExecAcc = 1258;              // D1258 REAL：测硬度定位执行.加速度（显示值）
        constexpr uint16_t HardnessExecDec = 1260;              // D1260 REAL：测硬度定位执行.减速度（显示值）
        constexpr uint16_t ThicknessMeasureTorqueTarget = 1280; // D1280 REAL：厚度测量控制.目标转矩（设定值）
        constexpr uint16_t ThicknessMeasureTorqueRamp = 1282;   // D1282 REAL：厚度测量控制.力矩斜坡（设定值）
        constexpr uint16_t ThicknessMeasureSpeedLimit = 1284;   // D1284 REAL：厚度测量控制.速度限制（设定值）
        constexpr uint16_t ThicknessHomeTorqueTarget = 1286;    // D1286 REAL：测厚伺服回原点控制.目标转矩（设定值）
        constexpr uint16_t ThicknessHomeTorqueRamp = 1288;      // D1288 REAL：测厚伺服回原点控制.力矩斜坡（设定值）
        constexpr uint16_t ThicknessHomeSpeedLimit = 1290;      // D1290 REAL：测厚伺服回原点控制.速度限制（设定值）
        constexpr uint16_t ThicknessTorqueExecTarget = 1292;    // D1292 REAL：测厚伺服力矩执行.目标转矩（显示值）
        constexpr uint16_t ThicknessTorqueExecRamp = 1294;      // D1294 REAL：测厚伺服力矩执行.力矩斜坡（显示值）
        constexpr uint16_t ThicknessTorqueExecSpeedLimit = 1296; // D1296 REAL：厚测厚伺服力矩执行.速度限制（显示值）
        constexpr uint16_t HardnessMeasureTorqueTarget = 1298;  // D1298 REAL：硬度测量控制.目标转矩（设定值）
        constexpr uint16_t HardnessMeasureTorqueRamp = 1300;     // D1300 REAL：硬度测量控制.力矩斜坡（设定值）
        constexpr uint16_t HardnessMeasureSpeedLimit = 1302;     // D1302 REAL：硬度测量控制.速度限制（设定值）
        constexpr uint16_t DiameterMeasureTorqueTarget = 1304;  // D1304 REAL：直径测量控制.目标转矩（设定值）
        constexpr uint16_t DiameterMeasureTorqueRamp = 1306;    // D1306 REAL：直径测量控制.力矩斜坡（设定值）
        constexpr uint16_t DiameterMeasureSpeedLimit = 1308;    // D1308 REAL：直径测量控制.速度限制（设定值）
        constexpr uint16_t HardnessHomeTorqueTarget = 1310;      // D1310 REAL：测硬度回原点控制.目标转矩（设定值）
        constexpr uint16_t HardnessHomeTorqueRamp = 1312;       // D1312 REAL：测硬度回原点控制.力矩斜坡（设定值）
        constexpr uint16_t HardnessHomeSpeedLimit = 1314;       // D1314 REAL：测硬度回原点控制.速度限制（设定值）
        constexpr uint16_t DiameterTorqueExecTarget = 1316;     // D1316 REAL：直径硬度力矩执行.目标转矩（显示值）
        constexpr uint16_t DiameterTorqueExecRamp = 1318;        // D1318 REAL：直径硬度力矩执行.力矩斜坡（显示值）
        constexpr uint16_t DiameterTorqueExecSpeedLimit = 1320; // D1320 REAL：直径硬度力矩执行.速度限制（显示值）
        constexpr uint16_t HardnessSyncTorqueTarget = 1322;     // D1322 REAL：硬度测量同步力矩.目标转矩（设定值）
        constexpr uint16_t HardnessSyncTorqueSpeedLimit = 1324; // D1324 REAL：硬度测量同步力矩.速度限制（设定值）
        constexpr uint16_t HardnessInitialTorque = 1326;        // D1326 REAL：测硬度力矩初始值（设定值）
        constexpr uint16_t ThicknessServoStopDec = 1340;        // D1340 REAL：测厚伺服停止减速度（设定值）
        constexpr uint16_t DiameterServoStopDec = 1342;         // D1342 REAL：直径硬度伺服停止减速度（设定值）

        // ================== 系统状态通道（读） ==================
        constexpr uint16_t RoundVibratorState = 2000;     // D2000 INT：圆形振动盘状态（显示值）
        constexpr uint16_t WeighUnitState = 2001;         // D2001 INT：称重单元状态（显示值）
        constexpr uint16_t LinearVibratorState = 2002;    // D2002 INT：直线振动盘状态（显示值）
        constexpr uint16_t ThicknessMeasureState = 2003;  // D2003 INT：厚度测量状态（显示值）
        constexpr uint16_t DiameterHardnessState = 2004;  // D2004 INT：直径硬度测量状态（显示值）

        // ================== 硬度采样数组（读） ==================
        // 硬度采样数组：D3000-D3998，共500个REAL值，间隔2
        // 访问方式：HardnessSamplesStart + index * HardnessSamplesStep
        // 例如：D3000 = HardnessSamplesStart + 0 * 2 = 3000
        //      D3002 = HardnessSamplesStart + 1 * 2 = 3002
        //      D3998 = HardnessSamplesStart + 499 * 2 = 3998
        constexpr uint16_t HardnessSamplesStart = 3000;   // D3000 REAL：硬度采样数组0（显示值）
        constexpr uint16_t HardnessSamplesEnd = 3998;   // D3998 REAL：硬度采样数组499（显示值）
        constexpr uint16_t HardnessSamplesStep = 2;       // 数组元素间隔：2个寄存器（REAL类型）
        constexpr uint16_t HardnessSamplesCount = 500;    // 数组元素总数：500个采样点
    }
}
