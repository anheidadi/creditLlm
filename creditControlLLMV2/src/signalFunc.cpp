//
// Created by 87293 on 2025/7/9.
//

#include "signalFunc.h"

static int8_t crc_tab16_init = 0;
static uint16_t crc_tab16[256];
std::string uint32ToUtcTime(uint32_t timestamp) {
    // 将时间戳转换为 time_t 类型
    std::time_t time = static_cast<std::time_t>(timestamp);

    // 获取 UTC 时间结构体
    std::tm* utcTimeInfo = std::gmtime(&time);

    // 格式化时间为字符串
    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", utcTimeInfo);

    return std::string(buffer);
}
void printUtcTime(uint32_t timestamp) {
    time_t time = static_cast<time_t>(timestamp);
    struct tm* utcTime = gmtime(&time); // 获取 UTC 时间
    char buffer[20];

    // 格式化输出，例如：2023-10-23 12:34:56
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", utcTime);
    std::cout << "UTC Time: " << buffer << std::endl;
}
static void init_crc16_tab( void ) {
    uint16_t i;
    uint16_t j;
    uint16_t crc;
    uint16_t c;
    for (i=0; i<256; i++) {
        crc = 0;
        c = i;
        for (j=0; j<8; j++) {
            if ( (crc ^ c) & 0x0001 ) crc = ( crc >> 1 ) ^ CRC_POLY_16;
            else crc = crc >> 1;
            c = c >> 1;
        }
        crc_tab16[i] = crc; }
    crc_tab16_init = 1;
} /* init_crc16_tab */
static uint16_t crc_modbus( const unsigned char *input_str, size_t num_bytes ) {

    uint16_t crc;
    const unsigned char *ptr;
    size_t a;
    if ( ! crc_tab16_init ) init_crc16_tab();
    crc = CRC_START_MODBUS;
    ptr = input_str;
    if ( ptr != nullptr ) for (a=0; a<num_bytes; a++) {

            crc = (crc >> 8) ^ crc_tab16[ (crc ^ (uint16_t) *ptr++) & 0x00FF ];
        }
    return crc;
} /* crc_modbus */
void printBuffer(const unsigned char *buffer, int bufferLen)
{
    printf("【Print Buffer】[");

    for (int i=0; i<bufferLen; i++){
        printf("%02X ", buffer[i]);
    }
    printf("]\n");
}
//替换并转义
bool checkByte(const unsigned char *data,size_t length){

    uint16_t test=crc_modbus(data+1,length-4 );

//    std::cout << "校验"  << std:: endl;
//    printf("%02X\n",test &0xFF);
//    printf("%02X\n",(test>>8) &0xFF);
//    printf("%02X\n",data[length-2]);
//    printf("%02X\n",data[length-3]);

    if (data[length-3]==(test &0xFF)  && data[length-2]==((test>>8) &0xFF)){
        return true;
    }
    return false;

}
std::vector<unsigned char> escapeBytes(const unsigned char* input, size_t length) {
    std::vector<unsigned char> output;
    for (size_t i = 0; i < length; ++i) {
        if (input[i] == 0xC0) {
            output.push_back(0xDB);
            output.push_back(0xDC);
        } else if (input[i] == 0xDB) {
            output.push_back(0xDB);
            output.push_back(0xDD);
        } else {
            output.push_back(input[i]);
        }
    }

    // 将 vector 转换为动态分配的 char 数组
    return output;

}
std::vector<unsigned char> escapeStructBytes(const RequestSignal& data) {
    // 将结构体视为字节数组
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&data);
    size_t size = sizeof(data);

    // 预分配空间（最坏情况每个字节变为两个）
    std::vector<unsigned char> result;
//    result.reserve(size * 2);
    //去掉帧头和尾
    result.push_back(0xC0);
    for (size_t i = 1; i < size-1; ++i) {
        uint8_t currentByte = bytes[i];

        if (currentByte == 0xC0) {
            result.push_back(0xDB);
            result.push_back(0xDC);
        } else if (currentByte == 0xDB) {
            result.push_back(0xDB);
            result.push_back(0xDD);
        } else {
            result.push_back(currentByte);
        }
    }
    result.push_back(0xC0);
    return result;
}
std::vector<unsigned char> unescapeData(const unsigned char* input, size_t length) {
    std::vector<unsigned char> output;
    output.push_back(0xC0);
    size_t i = 1;

    while (i < length-1) {
        unsigned char currentByte = static_cast<char>(input[i]);

        if (currentByte == 0xDB) {
            if (i + 1 >= length-1) {
                break;
            }

            ++i;
            unsigned char nextByte = static_cast<unsigned char>(input[i]);

            if (nextByte == 0xDC) {
                output.push_back(0xC0);
            } else if (nextByte == 0xDD) {
                output.push_back(0xDB);
            } else {
                output.push_back(currentByte);
                output.push_back(nextByte);
            }
            ++i;
        } else {
            output.push_back(currentByte);
            ++i;
        }
    }
    output.push_back(0xC0);
    return output;
}
void parseSignalStatus(const unsigned char * data,ssize_t length){
    //从32开始就是消息内容，包括消息长度，31+index
//    std::cout << length  << std:: endl;
    uint16_t msglen=static_cast<int>(data[31+1]) | (static_cast<int>(data[31+2])<<8);
//    printBuffer(data, length);
    int recLinkCode=static_cast<int>(data[31+17]) ;
//    printf("%02X\n",data[24]);
//    std::cout << "消息长度"  <<msglen << std:: endl;
    std::cout << "是否正常运行"  << std:: endl;
    std::cout << recLinkCode << std:: endl;


}
//得到灯色信息数据
lightGroup parseLightStatus(const std::vector<unsigned char>&data,ssize_t length){
    //parseLightStatus(buffer+44,bytes_received-47);  记住传入的索引

    lightGroup lightgroup;
    std::vector<RoadMSg> msg;

    uint32_t  utctime=static_cast<int>(data[17]) | (static_cast<int>(data[18])<<8)
                      | (static_cast<int>(data[19])<<16) | (static_cast<int>(data[20])<<24);
    lightgroup.currenttime=utctime;
    std::string utcTimeString = uint32ToUtcTime(lightgroup.currenttime);
    //std::cout << "UTC Time: " << utcTimeString << std::endl;
    int numRoad=data[44];
    int countBuffer=0;
    for(int i=0;i<numRoad;i++){
        uint16_t direction=static_cast<int>(data[44+countBuffer+1]) | (static_cast<int>(data[44+2+countBuffer])<<8);
        uint8_t lightCount=data[44+3+countBuffer];
        RoadMSg saveRoad;
        saveRoad.direction=direction;
        saveRoad.lightCount=lightCount;
        for (int j=0;j<lightCount;j++){
            LightData light;
            light.lightTime=data[44+7+countBuffer];
            light.lightColor=data[44+6+countBuffer];
            light.lightType=data[44+5+countBuffer];
            light.lightNum=data[44+4+countBuffer];
            saveRoad.lightgroup.push_back(light);
            countBuffer=countBuffer+4;

        }

        countBuffer=countBuffer+3;
        msg.push_back(saveRoad);
    }
    lightgroup.rmsg=msg;


/*    for(auto i:lightgroup.rmsg){
    //std::cout << "方向:" <<i.direction <<"灯色数量:" << i.lightCount<< std:: endl;
        for (auto j:i.lightgroup){
            if(j.lightNum==6){
                printf("灯编号:%d\n",j.lightNum);
                //printf("灯组类型:%d\n",j.lightType);
                //printf("灯组灯色:%d\n",j.lightColor);
                printf("剩余时间:%d\n",j.lightTime);
            }



        }
    }*/

  
    return lightgroup;



}
//请求得到信号机状态请求
std::vector<unsigned char> getRequestSignalStatus( ){
    unsigned char data[33];
    //链路码
    uint16_t linkCode=0b0000000000000011;
    data[0]=linkCode &0xFF;
    data[1]=(linkCode>>8) &0xFF;
    //发送方标识行政区划代码
    data[2]=110105 &0xFF;
    data[3]=(110105>>8) &0xFF;
    data[4]=(110105>>16) &0xFF;
    //发送方标识类型
    data[5]=0b1000000000000000 & 0xFF;
    data[6]=(0b1000000000000000>>8) & 0xFF;
    //发送方类型编号
    uint16_t scode=100;
    data[7]=scode & 0xFF;
    data[8]=(scode>>8) & 0xFF;


    //接收方标识行政区划代码
    data[9]=110106 &0xFF;
    data[10]=(110106>>8) &0xFF;
    data[11]=(110106>>16) &0xFF;
    //接受方标识类型
    data[12]=0b0001000000000000 & 0xFF;
    data[13]=(0b0001000000000000>>8) & 0xFF;
    //接受方类型编号
    data[14]=101 & 0xFF;
    data[15]=(101>>8) & 0xFF;
    //接受方时间戳


    uint32_t now=static_cast<uint32_t>(time(nullptr));

    data[16]=now & 0xFF;
    data[17]=(now>>8) & 0xFF;
    data[18]=(now>>16) & 0xFF;
    data[19]=(now>>24) & 0xFF;
    data[20]=0x0;
    data[21]=0x0;
    //接受方生存时间,暂时设置1s
    data[22]=0x10;
    //协议版本
    data[23]=0x10;
    //操作类型
    data[24]=0x87;
    //对象标识
    data[25]= 0x0103 &0xFF;
    data[26]= (0x0103>>8) &0xFF;
    //签名标记
    data[27]=0x0;
    //保留
    data[28]=0x0;
    data[29]=0x0;
    data[30]=0x0;
    //签名证书暂无
    //校验码
//    for(auto i:data){
//        printf("%02X ", i);
//    }
    printf("\n");
    uint16_t code= crc_modbus(data,31);
    data[31]=code & 0xFF;
    data[32]=(code>>8) & 0xFF;
//    for(auto i:data){
//        printf("%02X ", i);
//    }
    std::vector<unsigned char> temp=escapeBytes(data,33);
    char frameStart=0xC0;
    char frameEnd=0xC0;
    temp.insert(temp.begin(),frameStart);
    temp.insert(temp.end(),frameEnd);
    return temp;




}
//设置请求参数
void setSignalStatus(RequestSignal & requestStatus,int admincode ,int sendCode){
    requestStatus.linkCode[0]=0b0000000000000011  &0xFF;
    requestStatus.linkCode[1]=(0b0000000000000011>>8)  &0xFF;
    //暂定默认发送方行政代码
    requestStatus.senderAdminCode[0]=110105 &0xFF;
    requestStatus.senderAdminCode[1]=(110105>>8) &0xFF;
    requestStatus.senderAdminCode[2]=(110105>>16) &0xFF;
    requestStatus.senderIdType[0]=0b1000000000000000 & 0xFF;
    requestStatus.senderIdType[1]=(0b1000000000000000>>8)& 0xFF;
    requestStatus.senderCode[0]=100 &0xFF;
    requestStatus.senderCode[1]=(100>>8)&0xFF;

    requestStatus.receiverAdminCode[0]=admincode & 0xFF;
    requestStatus.receiverAdminCode[1]=(admincode>>8)& 0xFF;
    requestStatus.receiverAdminCode[2]=(admincode>>16) & 0xFF;
    requestStatus.receiverIdType[0]=0b0001000000000000 & 0xFF;
    requestStatus.receiverIdType[1]=(0b0001000000000000>>8)& 0xFF;
    requestStatus.receiverCode[0]=sendCode &0xFF;
    requestStatus.receiverCode[1]=(sendCode>>8) &0xFF;


}

void getFinalRequest(RequestSignal & requestFinal){
    uint32_t now=static_cast<uint32_t>(time(nullptr));
    std::string utcTimeString = uint32ToUtcTime(now);
    //std::cout << "发送的UTC Time: " << utcTimeString << std::endl;
    requestFinal.timestamp[0]=now & 0xFF;
    requestFinal.timestamp[1]=(now>>8) & 0xFF;
    requestFinal.timestamp[2]=(now>>16) & 0xFF;
    requestFinal.timestamp[3]=(now>>24) & 0xFF;
    unsigned char temp[35];
    memcpy(temp,&requestFinal,35);



    uint16_t cCode=crc_modbus(temp+1,31);
    requestFinal.testCode[0]=cCode & 0xFF;
    requestFinal.testCode[1]=(cCode>>8) & 0xFF;

}

std::vector<colorStep> parseColorStep(const std::vector<unsigned char>&data,ssize_t length){
//    printf("消息长度:%d\n",data[44]);
//    printf("进口总数量:%d\n",data[45]);

    std::vector<colorStep> result;
    int countBuffer=0;
    int inCount=data[45];
    for(int i=0;i<inCount;i++){
        colorStep cs;
        cs.direction=static_cast<int>(data[countBuffer+46]) | (static_cast<int>(data[47+countBuffer])<<8);
        cs.lightCount=data[48+countBuffer];
        int lightCount=data[48+countBuffer];
        for(int j=0;j<lightCount;j++){
            colorMsg cm;
            cm.lightNum=data[49+countBuffer];
            cm.lightType=data[50+countBuffer];
            cm.colorstep=data[51+countBuffer];


            int cstep=data[51+countBuffer];
            for(int k=0;k<cstep;k++ ){
                stepSeries sseries;
                sseries.lightcolor=data[52+countBuffer];
                sseries.timeLength=static_cast<int>(data[countBuffer+53]) | (static_cast<int>(data[54+countBuffer])<<8);
//                printf("灯色:%d\t",data[52+countBuffer]);
//                printf("时间长度:%d\n",static_cast<int>(data[countBuffer+53]) | (static_cast<int>(data[54+countBuffer])<<8));
                countBuffer=countBuffer+3;
                cm.ss.push_back(sseries);
            }
            cs.colormsg.push_back(cm);
            countBuffer=countBuffer+3;

        }
        result.push_back(cs);
        countBuffer=countBuffer+3;

    }
    printf("进口总数量:%d\n",result.size());

    for(auto a:result){
        std::cout << "---------------start------------------"  << std:: endl;
        printf("该进口方向:%d\n",a.direction);
        printf("该进口灯组数量:%d\n",a.lightCount);
        for(auto b:a.colormsg){
            printf("灯组编号:%d\t",b.lightNum);
            printf("灯组类型:%d\t",b.lightType);
            printf("色步数:%d\n",b.colorstep);
            for(auto c:b.ss){
                printf("灯色:%d\t",c.lightcolor);
                printf("时间长度:%d\n",c.timeLength);
            }
        }

    }
    return  result;
}

std::vector<unsigned char> getControlQueset(uint8_t op){

    unsigned char data[46];
    //链路码
    uint16_t linkCode=0b0000000000000011;
    data[0]=linkCode &0xFF;
    data[1]=(linkCode>>8) &0xFF;
    //发送方标识行政区划代码
    data[2]=110105 &0xFF;
    data[3]=(110105>>8) &0xFF;
    data[4]=(110105>>16) &0xFF;
    //发送方标识类型
    data[5]=0b1100000000000000 & 0xFF;
    data[6]=(0b1100000000000000>>8) & 0xFF;
    //发送方类型编号
    uint16_t scode=100;
    data[7]=scode & 0xFF;
    data[8]=(scode>>8) & 0xFF;


    //接收方标识行政区划代码
    data[9]=0 &0xFF;
    data[10]=(0>>8) &0xFF;
    data[11]=(0>>16) &0xFF;
    //接受方标识类型
    data[12]=0b0001000000000000 & 0xFF;
    data[13]=(0b0001000000000000>>8) & 0xFF;
    //接受方类型编号
    data[14]=1 & 0xFF;
    data[15]=(1>>8) & 0xFF;
    //接受方时间戳


    uint32_t now=static_cast<uint32_t>(time(nullptr));

    data[16]=now & 0xFF;
    data[17]=(now>>8) & 0xFF;
    data[18]=(now>>16) & 0xFF;
    data[19]=(now>>24) & 0xFF;
    data[20]=0x0;
    data[21]=0x0;
    //接受方生存时间,暂时设置1s
    data[22]=0x01;
    //协议版本
    data[23]=0x10;
    //操作类型
    data[24]=0x81;
    //对象标识
    data[25]= 0x2401 &0xFF;
    data[26]= (0x2401>>8) &0xFF;
    //签名标记
    data[27]=0x0;
    //保留
    data[28]=0x0;
    data[29]=0x0;
    data[30]=0x0;
    //签名证书暂无
    //校验码
//    for(auto i:data){
//        printf("%02X ", i);
//    }
    data[31]=13&0xFF;
    data[32]=(13>>8)&0xFF;
//经度
    data[33]=0x0;
    data[34]=0x0;
    data[35]=0x0;
    data[36]=0x0;
//纬度
    data[37]=0x0;
    data[38]=0x0;
    data[39]=0x0;
    data[40]=0x0;
//海拔高度
    data[41]=0x0;
    data[42]=0x0;
//手动控制
    data[43]=op;
    printf("\n");
    uint16_t code= crc_modbus(data,44);
    data[44]=code & 0xFF;
    data[45]=(code>>8) & 0xFF;

    std::vector<unsigned char> temp=escapeBytes(data, sizeof(data));
    char frameStart=0xC0;
    char frameEnd=0xC0;
    temp.insert(temp.begin(),frameStart);
    temp.insert(temp.end(),frameEnd);

    return temp;

}

void isSetSuccess(const std::vector<unsigned char> &data,size_t length){
//    std::cout << "--------------------------------------------------"  << std:: endl;
//
//    printf("\n经度%d\n",static_cast<int>(data[33]) |
//    (static_cast<int>(data[34])<<8) |  (static_cast<int>(data[35])<<16) | (static_cast<int>(data[36])<<24)  );

    uint16_t msglen=static_cast<int>(data[31+1]) | (static_cast<int>(data[31+2])<<8);
//    std::cout << "消息长度"  << msglen<<std:: endl;
//    printf("操作类型%02X\n",data[25]);
//    //手动控制
//    printf("手动控制%02X\n",data[44]);
//    printf("手动控制%02X\n",data[length-5]);
    //控制结果
//    printf("控制结果%02X\n",data[length-4]);
    printf("控制结果%02X\n",data[45]);



}
std::string decimalToBinaryFast(int decimal) {
    std::bitset<32> binary(decimal);      // 32位存储，自动处理负数（补码形式）
    std::string result = binary.to_string();
    auto firstOne = result.find('1');   //去除前导0（可选）
    return (firstOne != std::string::npos) ? result.substr(firstOne) : "0";
}
bool isLightGreen(int lightType, int lightColor) {
    // 将颜色值转换为二进制字符串
    std::string binaryColor = decimalToBinaryFast(lightColor);
    // 补齐到8位
    while (binaryColor.length() < 8) {
        binaryColor = "0" + binaryColor;
    }

    // 如果长度超过8位，取最后8位
    if (binaryColor.length() > 8) {
        binaryColor = binaryColor.substr(binaryColor.length() - 8);
    }


    // 根据灯组类型判断绿色信号的位置
    if (lightType >= 1 && lightType <= 12) {
        // 灯组类型 1~12：Bit5~Bit4 用于表示绿色发光单元
        // 从右往左数，Bit5~Bit4 对应索引 5,4
        if (binaryColor.length() >= 6) {
            // 对于8位二进制，从右往左的索引是：7,6,5,4,3,2,1,0
            // Bit5~Bit4对应的是位置5,4，也就是索引3,2
            // 但是根据你的描述，68的二进制是1000100，Bit5~Bit4应该是10
            // 让我重新计算：对于1000100，从右往左数，位置5,4对应的是10
            std::string greenBits = binaryColor.substr(2, 2);
            return greenBits == "10"  ;
            //return greenBits == "10" || greenBits == "11" ; // 2的二进制表示是10
        }
    } else if (lightType >= 13 && lightType <= 15) {
        // 灯组类型 13~15：Bit5~Bit4 用于表示通行信号发光单元
        if (binaryColor.length() >= 6) {
            std::string greenBits = binaryColor.substr(2, 2);

            return greenBits == "10"; // 2的二进制表示是10
        }
    }

    return false;
}
int findGreenLightScheme(const std::vector<std::vector<int>>& schemes, const lightGroup& lg) {
    // 遍历每个方案
    for (int schemeIndex = 0; schemeIndex < schemes.size(); ++schemeIndex) {
        const std::vector<int>& scheme = schemes[schemeIndex];
        bool allLightsGreen = true;
        // 检查方案中的每个灯组编号
        for (int lightNum : scheme) {
            bool foundLight = false;
            // 在lightGroup中查找对应的灯组
            for (const RoadMSg& road : lg.rmsg) {
                for (const LightData& light : road.lightgroup) {
                    if (light.lightNum == lightNum) {
                        foundLight = true;
                        // 检查该灯组是否为绿色
                        if (!isLightGreen(light.lightType, light.lightColor)) {
                            allLightsGreen = false;
                            break;
                        }
                        break;
                    }
                }
                if (!allLightsGreen) break;
            }
            // 如果没找到对应的灯组，该方案不符合条件
            if (!foundLight) {
                allLightsGreen = false;
                break;
            }
        }
        // 如果当前方案的所有灯组都是绿色，返回方案位置（从1开始）
        if (allLightsGreen) {
            return schemeIndex + 1;
        }
    }
    // 如果没有找到符合条件的方案，返回0
    return 0;
}
//UDP类
UdpClient::UdpClient(const std::string& ip, int port) : sockfd_(-1) {
//    //设置配时方案
//    signal_scheme={{6},{13,14},{2}  };
//    query_id={6,13,2};
//    //设置车道和信号机对应的关系，跟配时方案元素个数一致.
//    lane_releative={{{10,11}},    {{25,26,27}},  {{1,2}}};
//    lane_dir={{1},{3},{0}};

    sockfd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd_ < 0) {
        throw std::runtime_error("Failed to create socket: " + std::string(strerror(errno)));
    }

    memset(&server_addr_, 0, sizeof(server_addr_));
    server_addr_.sin_family = AF_INET;
//    server_addr_.sin_addr.s_addr = INADDR_ANY;
    server_addr_.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &server_addr_.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");

    }


    timeout.tv_sec = TIMEOUT_SECONDS;  // 5秒
    timeout.tv_usec = 0;               // 微秒部分为
    if (setsockopt(sockfd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Setsockopt failed");
        close(sockfd_);

    }

    //self object
    lightRes.operationType=0x87;
    lightRes.objectId[0]=0x0103& 0xFF;
    lightRes.objectId[1]=(0x0103>>8)& 0xFF;
    setSignalStatus(lightRes,0,1);

    //色步结构
    stepRes.operationType=0x80;
    stepRes.objectId[0]=0x0301 & 0xFF;
    stepRes.objectId[1]=(0x0301>>8)& 0xFF;
    setSignalStatus(stepRes,0,1);

    statusRes.operationType=0x80;
    statusRes.objectId[0]=0x0101 & 0xFF;
    statusRes.objectId[1]=(0x0101>>8)& 0xFF;
    setSignalStatus(statusRes,0,1);


}
// 设置方案参数
void UdpClient::set_scheme_paras(const std::string inter){
    if (inter == "大灰厂路口"){
        int current_scheme=get_current_scheme_dahuichanglu();
        // 根据当前方案编号加载对应配置
        switch (current_scheme) {
            case 3:
                signal_scheme = {{6},{13,14},{2}};
                query_id = {6,13,2};
                lane_releative = {{{10,11}}, {{25,26,27}}, {{1,2}}};
                lane_dir = {{1},{3},{0}};
                break;
            case 5:
                signal_scheme = {{6,14},{13},{2}};
                query_id = {6,13,2};
                lane_releative = {{{10,11},{26,27}}, {{25}}, {{1,2}}};
                lane_dir = {{1,3},{3},{0}};
                break;
            case 8:
                signal_scheme = {{6},{13,14},{2}};
                query_id = {6,13,2};
                lane_releative = {{{10,11}}, {{25,26,27}}, {{1,2}}};
                lane_dir = {{1},{3},{0}};
                break;
            case 6:
                signal_scheme = {{6,14},{13},{2}};
                query_id = {6,13,2};
                lane_releative = {{{10,11},{26,27}}, {{25}}, {{1,2}}};
                lane_dir = {{1,3},{3},{0}};
                break;
            case 4:
                signal_scheme = {{6},{13,14},{2}};
                query_id = {6,13,2};
                lane_releative = {{{10,11}}, {{25,26,27}}, {{1,2}}};
                lane_dir = {{1},{3},{0}};
                break;
            case 7:
                signal_scheme = {{6,14},{13},{2}};
                query_id = {6,13,2};
                lane_releative = {{{10,11},{26,27}}, {{25}}, {{1,2}}};
                lane_dir = {{1,3},{3},{0}};
                break;
            default:
                // 默认方案或报错
                std::cerr << "未知方案: " << current_scheme << std::endl;
                break;
        }
    }
    else if(inter == "西局南街路口"){
        int current_scheme = get_current_scheme_xijunanjielu();
        switch (current_scheme) {
            case 1:
                signal_scheme = {{2,10},{6,14}};  // 灯组编号
                query_id = {2,6};
                lane_releative = {{{1,2},{17,18}}, {{9,10},{25}}}; // 可能多车道
                lane_dir = {{0,2},{1,3}};
                break;
            case 2:
                signal_scheme = {{2},{10},{6}};
                query_id = {10,2,6};
                lane_releative = {{{17,18}}, {{1,2},{17,18}}, {{9,10},{25}}};
                lane_dir = {{2},{0,2},{1,3}};
                break;
            case 3:
                signal_scheme = {{2},{10},{6}};
                query_id = {10,2,6};
                lane_releative = {{{17,18}}, {{1,2},{17,18}}, {{9,10},{25}}};
                lane_dir = {{2},{0,2},{1,3}};
                break;
            default:
                // 默认方案或报错
                std::cerr << "未知方案: " << current_scheme << std::endl;
                break;
        }
    }
    else if (inter == "yizelukou"){
        int current_scheme = get_current_scheme_xijunanjielu();
        switch (current_scheme) {
            case 1:
                signal_scheme = {{2,10},{6,14}};  // 灯组编号
                query_id = {2,6};
                lane_releative = {{{1,2},{17,18}}, {{9,10},{25,26}}}; // 可能多车道
                lane_dir = {{0,2},{1,3}};
                break;
            case 2:
                signal_scheme = {{2,10},{6,14}};  // 灯组编号
                query_id = {2,6};
                lane_releative = {{{1,2},{17,18}}, {{9,10},{25,26}}}; // 可能多车道
                lane_dir = {{0,2},{1,3}};
                break;
            case 3:
                signal_scheme = {{2,10},{6,14}};  // 灯组编号
                query_id = {2,6};
                lane_releative = {{{1,2},{17,18}}, {{9,10},{25,26}}}; // 可能多车道
                lane_dir = {{0,2},{1,3}};
                break;
            default:
                // 默认方案或报错
                std::cerr << "未知方案: " << current_scheme << std::endl;
                break;
        }
    }
    else{
        // 默认方案或报错
        std::cerr << "未知路口" << std::endl;
    }
}
//时间段判断
bool isTimeInRange(int start_hour, int start_minute, int end_hour, int end_minute) {
    // 获取当前系统时间
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm* local_tm = std::localtime(&now_c);

    int current_hour = local_tm->tm_hour;
    int current_minute = local_tm->tm_min;

    // 将时间转换为分钟数进行比较
    int current_total_minutes = current_hour * 60 + current_minute;
    int start_total_minutes = start_hour * 60 + start_minute;
    int end_total_minutes = end_hour * 60 + end_minute;

    if (start_total_minutes < end_total_minutes) {
        // 正常时间段，如 08:30-17:30
        return current_total_minutes >= start_total_minutes && current_total_minutes < end_total_minutes;
    } else {
        // 跨天时间段，如 23:30-05:30
        return current_total_minutes >= start_total_minutes || current_total_minutes < end_total_minutes;
    }
}
//获取配时方案编号
int UdpClient::get_current_scheme_dahuichanglu() {
    int scheme_num = -1;

    if (isTimeInRange(5,000, 7,00)) {
        scheme_num = 3;
    } else if (isTimeInRange(7,000, 9,00)) {
        scheme_num = 5;
    } else if (isTimeInRange(9,00, 17,00)) {
        scheme_num = 8;
    } else if (isTimeInRange(17,00, 19,00)) {
        scheme_num = 6;
    } else if (isTimeInRange(19,00, 23,00)) {
        scheme_num = 4;
    } else if (isTimeInRange(23,00, 5,00)) {  // 跨天：23:00 到次日 05:00
        scheme_num = 7;
    }

    return scheme_num;
}
int UdpClient::get_current_scheme_xijunanjielu() {
    int scheme_num = -1;

    if (isTimeInRange(6,00, 7,00)) {
        scheme_num = 2;
    } else if (isTimeInRange(7,00, 9,30)) {
        scheme_num = 3;
    } else if (isTimeInRange(9,30, 14,30)) {
        scheme_num = 2;
    } else if (isTimeInRange(14,30, 19,30)) {
        scheme_num = 3;
    } else if (isTimeInRange(19,30, 22,00)) {
        scheme_num = 2;
    } else if (isTimeInRange(22,00, 6,00)) {  // 跨天：22:00 到次日 06:00
        scheme_num = 1;
    }

    return scheme_num;
}

void UdpClient::queryLight(){
    len_ = sizeof(server_addr_);
    getFinalRequest(lightRes);
    std::vector<unsigned char>sendLightRes=escapeStructBytes(lightRes);
    ssize_t bytes_sent;
    ssize_t bytes_received;
    std::cout << sendLightRes.size()  << std:: endl;
    bytes_sent = sendto(
            sockfd_,
            sendLightRes.data(),
            sendLightRes.size(),
            0,
            (const struct sockaddr *)&server_addr_,
            sizeof(server_addr_)
    );

    //printBuffer( sendLightRes.data(),sendLightRes.size());
    while (running){
        bytes_received = recvfrom(
                sockfd_,
                buffer,
                BUFFER_SIZE,
                0,
                (struct sockaddr *)&server_addr_,
                &len_
        );

        if(bytes_received<=0){
            std::cout << "接收失败" <<std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(5));
            continue;
        }
        //printBuffer(buffer,bytes_received );
        std::vector<unsigned char > temp_light=unescapeData(buffer,bytes_received);
        unsigned char tt[temp_light.size()];
        memcpy(tt,temp_light.data(),temp_light.size());

        if(!checkByte(tt,sizeof (tt))){
            std::cout << "校验失败，有问题"  << std:: endl;
            continue;
        }

        uint16_t x=static_cast<int>(temp_light[26]) | (static_cast<int>(temp_light[27])<<8);
        if (temp_light[25]==0x82 || x==0x0103){
            light_group=parseLightStatus(temp_light,bytes_received);
//            int pos= findGreenLightScheme(signal_scheme,light_group);
//            std::cout << "当前处于相位阶段:"  <<pos <<std:: endl;

        }else if(temp_light[25]==0x84 || x==0x2401){
            printf("手动控制类型%02X,手动控制结果%02X\n",temp_light[44],temp_light[45]);
        }else if(temp_light[25]==0x83 || x==0x0101){
            int recLinkCode=static_cast<int>(temp_light[31+17]) ;
//            std::cout << " 设备运行状态:  " << recLinkCode <<std::endl;
        }


    }
}

void UdpClient::stop() {
    running= false;
}
void UdpClient::queryStep() {
    len_ = sizeof(server_addr_);
    getFinalRequest(stepRes);
    std::vector<unsigned char>sendStepRes=escapeStructBytes(stepRes);
    ssize_t bytes_sent;
    ssize_t bytes_received;

    bytes_sent = sendto(
            sockfd_,
            sendStepRes.data(),
            sendStepRes.size(),
            0,
            (const struct sockaddr *)&server_addr_,
            sizeof(server_addr_)
    );
    for (int i=0;i<10;i++){
        bytes_received = recvfrom(
                sockfd_,
                buffer,
                BUFFER_SIZE,
                0,
                (struct sockaddr *)&server_addr_,
                &len_
        );
        std::vector<unsigned char> data=unescapeData(buffer,bytes_received);
        uint16_t x=static_cast<int>(data[26]) | (static_cast<int>(data[27])<<8);
        if (data[25]==0x83 || x==0x0301){
            step_data=parseColorStep(data,bytes_received);
            break;

        }

    }



}

int UdpClient::getCurrentPhase() {
    if (light_group.rmsg.size()<1){
        return -1;
    }
    return findGreenLightScheme(signal_scheme,light_group);
}


void UdpClient::controlSignal() {
//    std::vector<unsigned char> controlRes1=getControlQueset(0xFF);
    ssize_t bytes_sent;
    ssize_t bytes_received;

    std::vector<unsigned char> controlRes2=getControlQueset(0x11);
    bytes_sent = sendto(
            sockfd_,
            controlRes2.data(),
            controlRes2.size(),
            0,
            (const struct sockaddr *)&server_addr_,
            sizeof(server_addr_)
    );


}

int UdpClient::calculateTimeLength(int id) {
    if(step_data.size()==0){
        std::cout << "信号机暂无方案"  << std:: endl;
        return 0;
    }
    int curr_time=0;
    for (auto dir:step_data){
        for (auto step:dir.colormsg){
            if(step.lightNum==id){
                for (auto lampColor:step.ss){
                    //为了保证函数的使用，设置isLightGreen函数的lighttype固定2
                    if(isLightGreenV2(2,lampColor.lightcolor)){
                        curr_time+=lampColor.timeLength;
//                        return lampColor.timeLength;
                    }
                }
            }

        }

    }
    if (curr_time>0){
        return curr_time;
    }
    //return -1代表没找到
    return -1;
}

//  判断当前相位有误行人灯
bool UdpClient::has_Pedestrian_light(){
    std::vector<int> pedestrian_light={4,8,12,16}; // 行人灯灯组编号
    if(light_group.rmsg.size()<=0){
        std::cout << "当前相阶对应数据暂无"  << std:: endl;
        return false;
    }
    for(auto intersection:light_group.rmsg){
        for(auto lighetMg:intersection.lightgroup){
//            增加是否为绿灯匹配 bite5 bite4 的值为2 2为亮灯 lightColor=
            for(int p_light:pedestrian_light){
                if(lighetMg.lightNum==p_light){
                    return true;
                }
            }
        }
    }
}

int UdpClient::colorTime(int id) {
    if(light_group.rmsg.size()<=0){
        std::cout << "当前相阶对应数据暂无"  << std:: endl;
        return 0;
    }
    for(auto intersection:light_group.rmsg){
        for(auto lighetMg:intersection.lightgroup){
//            增加是否为绿灯匹配 bite5 bite4 的值为2 lightColor=
            if(lighetMg.lightNum==id){
                return lighetMg.lightTime;
            }
        }
    }
    return -1;
}
void UdpClient::enterControl() {
    std::vector<unsigned char> controlRes1=getControlQueset(0xFF);
    ssize_t bytes_sent;
    ssize_t bytes_received;
    bytes_sent = sendto(
            sockfd_,
            controlRes1.data(),
            controlRes1.size(),
            0,
            (const struct sockaddr *)&server_addr_,
            sizeof(server_addr_)
    );


}
void UdpClient::exitControl() {
    ssize_t bytes_sent;
    ssize_t bytes_received;
    std::vector<unsigned char> controlRes3=getControlQueset(0x00);
    bytes_sent = sendto(
            sockfd_,
            controlRes3.data(),
            controlRes3.size(),
            0,
            (const struct sockaddr *)&server_addr_,
            sizeof(server_addr_)
    );
    std::this_thread::sleep_for(std::chrono::seconds(1));

}
void UdpClient::heartbeat() {

    ssize_t bytes_sent;
    ssize_t bytes_received;
    while (running){
        getFinalRequest(statusRes);
        std::vector<unsigned char>sendStatusResRes=escapeStructBytes(statusRes);
        bytes_sent = sendto(
                sockfd_,
                sendStatusResRes.data(),
                sendStatusResRes.size(),
                0,
                (const struct sockaddr *)&server_addr_,
                sizeof(server_addr_)
        );

        //std::cout << "已经发送一次心跳 " << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(2));

    }
}
void UdpClient::continuousControl() {
    while (running){
        enterControl();
        std::this_thread::sleep_for(std::chrono::seconds(600));
    }
}

bool isLightGreenV2(int lightType, int lightColor) {
    // 将颜色值转换为二进制字符串
    std::string binaryColor = decimalToBinaryFast(lightColor);
    // 补齐到8位
    while (binaryColor.length() < 8) {
        binaryColor = "0" + binaryColor;
    }

    // 如果长度超过8位，取最后8位
    if (binaryColor.length() > 8) {
        binaryColor = binaryColor.substr(binaryColor.length() - 8);
    }


    // 根据灯组类型判断绿色信号的位置
    if (lightType >= 1 && lightType <= 12) {
        // 灯组类型 1~12：Bit5~Bit4 用于表示绿色发光单元
        // 从右往左数，Bit5~Bit4 对应索引 5,4
        if (binaryColor.length() >= 6) {
            // 对于8位二进制，从右往左的索引是：7,6,5,4,3,2,1,0
            // Bit5~Bit4对应的是位置5,4，也就是索引3,2
            // 但是根据你的描述，68的二进制是1000100，Bit5~Bit4应该是10
            // 让我重新计算：对于1000100，从右往左数，位置5,4对应的是10
            std::string greenBits = binaryColor.substr(2, 2);
            return greenBits == "10"  ; // 2的二进制表示是10
        }
    } else if (lightType >= 13 && lightType <= 15) {
        // 灯组类型 13~15：Bit5~Bit4 用于表示通行信号发光单元
        if (binaryColor.length() >= 6) {
            std::string greenBits = binaryColor.substr(2, 2);

            return greenBits == "10"; // 2的二进制表示是10
        }
    }

    return false;
}