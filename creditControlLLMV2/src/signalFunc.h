//
// Created by 87293 on 2025/7/9.
//

#ifndef CREDITCONTROLLLM_SIGNALFUNC_H
#define CREDITCONTROLLLM_SIGNALFUNC_H
#include "signalData.h"
#define SERVER_IP "192.168.2.100"
#define SERVER_PORT  35102
#define CLIENT_PORT 12346
#define BUFFER_SIZE 1024
#define TIMEOUT_SECONDS 5

#define CRC_POLY_16 0xA001
#define CRC_START_16 0x0000
#define CRC_START_MODBUS 0xFFFF

//打印时间
std::string uint32ToUtcTime(uint32_t timestamp);
//crc校验
static void init_crc16_tab( void );
static uint16_t crc_modbus( const unsigned char *input_str, size_t num_bytes );
//请求例子
std::vector<unsigned char> getRequestSignalStatus( );
//打印消息
void printBuffer(const unsigned char *buffer, int bufferLen);
//解析信号灯状态
void parseSignalStatus(const std::vector<unsigned char>&data,ssize_t length);
//解析实时灯色
lightGroup parseLightStatus(const std::vector<unsigned char>&data,ssize_t length);
//设置请求参数
void setSignalStatus(RequestSignal & requestStatus,int admincode ,int sendCode);
//得到实时的请求
void getFinalRequest(RequestSignal & requestFinal);
//转义
std::vector<unsigned char> escapeBytes(const unsigned char* input, size_t length);
std::vector<unsigned char> escapeStructBytes(const RequestSignal& data);
//核对检验
bool checkByte(const unsigned char *data,size_t length);
//反转义消息
std::vector<unsigned char> unescapeData(const unsigned char* input, size_t length);
//解析色步信息
std::vector<colorStep> parseColorStep(const unsigned char * data,ssize_t length);
void isSetSuccess(const std::vector<unsigned char> &data,size_t length);
std::vector<unsigned char> getControlQueset(uint8_t op);

std::string decimalToBinaryFast(int decimal);
bool isLightGreen(int lightType, int lightColor);
int findGreenLightScheme(const std::vector<std::vector<int>>& schemes, const lightGroup& lg);
bool isLightGreenV2(int lightType, int lightColor);
class UdpClient {
public:
    // 构造函数：创建socket并设置服务器地址
    UdpClient(const std::string& ip, int port);

    // 析构函数：关闭socket
    ~UdpClient() {
        if (sockfd_ >= 0) {
            close(sockfd_);
        }
    }

    // 发送数据到服务器
    ssize_t send(const void* data, size_t len) const {
        ssize_t bytes_sent = sendto(
                sockfd_,
                data,
                len,
                0,
                reinterpret_cast<const sockaddr*>(&server_addr_),
                sizeof(server_addr_)
        );

        if (bytes_sent < 0) {
            throw std::runtime_error("Send failed: " + std::string(strerror(errno)));
        }
        return bytes_sent;
    }

    // 接收数据（可选参数获取发送方地址）
    ssize_t receive(void* buffer, size_t buffer_len,
                    struct sockaddr_in* src_addr = nullptr,
                    socklen_t* addrlen = nullptr) const {
        ssize_t bytes_received = recvfrom(
                sockfd_,
                buffer,
                buffer_len,
                0,
                reinterpret_cast<sockaddr*>(src_addr),
                addrlen
        );

        if (bytes_received < 0) {
            throw std::runtime_error("Receive failed: " + std::string(strerror(errno)));
        }
        return bytes_received;
    }
    //循环接受发送的数据
    void queryLight();
    void queryStep();
    //停止接受循环
    void stop();
    int getCurrentPhase();
    void controlSignal();
    int calculateTimeLength(int id);
    int colorTime(int id);
    //获取配时方案
//    int get_current_scheme();
	    //获取配时方案
    int get_current_scheme_dahuichanglu();
    int get_current_scheme_xijunanjielu();
//    设置方案参数
//    void set_scheme_paras();
	//    设置方案参数
    void set_scheme_paras(const std::string inter);
	//    判断当前相位有无行人灯
    bool has_Pedestrian_light();
    //单纯进入手动控制
    void enterControl();
    //退出手动控制
    void exitControl();
    //发送心跳，一直查询信号机
    void heartbeat();
    void continuousControl();


public:
    int sockfd_;
    sockaddr_in server_addr_;
    struct timeval timeout;
    std::atomic<bool> running{true};
    RequestSignal lightRes;
    RequestSignal stepRes;
    RequestSignal statusRes;
    lightGroup light_group;
    std::vector<colorStep> step_data;
    //信号方案
    std::vector<std::vector<int>> signal_scheme;
    std::vector<int>query_id;
    //雷视和信号机车道对应关系
    std::vector<std::vector<std::vector<int>>> lane_releative;
    //车道号和方向对应关系
    std::vector<std::vector<int>> lane_dir;
    socklen_t len_ ;
    unsigned char buffer[BUFFER_SIZE];
};
#endif //CREDITCONTROLLLM_SIGNALFUNC_H
