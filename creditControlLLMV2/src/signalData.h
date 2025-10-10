//
// Created by 87293 on 2025/7/24.
//

#ifndef CREDITCONTROLLLM_SIGNALDATA_H
#define CREDITCONTROLLLM_SIGNALDATA_H
#include "includeHeader.h"
struct stepSeries{
    int lightcolor;
    int timeLength;

};
struct colorMsg{
    //灯组编号
    int lightNum;
    //灯组类型
    int lightType;
    int colorstep;
    std::vector<stepSeries> ss;
};
//接受色步信息
struct colorStep{
    int direction;
    int lightCount;
    std::vector<colorMsg> colormsg;
};

struct RequestSignal{
    //帧开始
    uint8_t start=0xC0;
    //链路码
    char linkCode[2];
    //发送方行政区域
    char senderAdminCode[3];
    //发送方标识类型
    char senderIdType[2];
    //发送方编号
    char senderCode[2];
    //接受方行政区域
    char receiverAdminCode[3];
    //接受方标识类型
    char receiverIdType[2];
    //接受方编号
    char receiverCode[2];
    //时间戳
    char  timestamp[4];
    char  retainTime[2];
    //生存时间 暂定1s
    uint8_t saveTime=0x5;
    //协议版本
    uint8_t protocolVersion=0x10;
    //操作类型
    uint8_t operationType=0x80;
    //对象标识
    char objectId[2];
    //签名标记
    uint8_t signatureFlag=0x0;
    //保留3位
    uint8_t save1=0x0;
    uint8_t save2=0x0;
    uint8_t save3=0x0;
    //校验码
    char testCode[2];
    uint8_t end=0xC0;


};

//每个灯色组信息，一个进口有多个灯色组
struct LightData{
    //灯组编号
    int lightNum;
    //灯组类型
    int lightType;
    //灯组颜色
    int lightColor;
    //剩余时间
    int lightTime;


};
//单个路口信息
struct RoadMSg{
    //进口方向
    uint32_t currenttime;
    int direction;
    int lightCount;
    std::vector<LightData>lightgroup;

};
struct lightGroup{
    uint32_t currenttime;
    std::vector<RoadMSg> rmsg;

};


#endif //CREDITCONTROLLLM_SIGNALDATA_H
