#include <iostream>
#include <vector>
#include <memory>
#include <map>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <ctime> // Added for ctime
#include <fstream>
#include <sstream> // Added for std::ostringstream
#include <chrono> // Added for time control
#include <thread> // Added for threading
#include <atomic> // Added for atomic operations
#include <mutex>
#include "Logger.h"
#define CORE_LANES 8
#define MAX_EXTENDED_LANES 32
#define MAX_LANE_NUM 254
Logger logger("../logs/radardata.log");
struct Lane{
    uint8_t laneNum; 
    uint8_t LaneQueueLength; 
    uint8_t headLength; 
    uint8_t rearLength; 
    uint8_t channelQueueLength; 
    uint8_t channelCarCount; 
    uint8_t spaceOccupancy; 
    uint8_t avgSpeed; 
    uint8_t distribution; 
    uint8_t carHeadPos; 
    uint8_t carHeadSpeed; 
    uint8_t carRearPos; 
    uint8_t carRearSpeed;};
std::vector<float> calculateAvgOccupancy(const std::vector<std::vector<int>>& dirGroups, const std::vector<std::vector<std::vector<int>>>& laneGroups);
std::string vectorToHexString(const std::vector<unsigned char>& vec) {
    std::ostringstream oss;
    for (size_t i = 0; i < vec.size(); ++i) {
        if (i != 0) {
            oss << " ";
        }
        unsigned char c = static_cast<unsigned char>(vec[i]);  // 防止符号扩展
        oss << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << static_cast<int>(c);
    }
    return oss.str();
}
std::string intSecondsToDateString(int seconds, bool useLocalTime = true) {
    std::tm* timeinfo;
    std::time_t timestamp = static_cast<std::time_t>(seconds);

    if (useLocalTime) {
        timeinfo = std::localtime(&timestamp); // 本地时间
    } else {
        timeinfo = std::gmtime(&timestamp);    // UTC 时间
    }

    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeinfo);
    return std::string(buffer);
}
typedef struct {
    uint8_t start=0x7E; 
    uint8_t link_address; 
    uint8_t protocol_ver=0x20; 
    uint8_t operation_type=0x82; 
    uint8_t object_id; 
    uint8_t timestamp[4]; 
    uint8_t laneCount; 
    std::vector<Lane> laneData; 
    uint8_t checksum; 
    uint8_t end=0x7E;
} ReceivedFrame;

//替换转义
std::vector<unsigned char> replaceBytes_radar(const char* input, size_t length) {
    std::vector<unsigned char> result;
    if (length == 0) return result;
    result.push_back(input[0]);
    size_t i = 1;
    while (i < length-1) {
        if (input[i] == 0x7D && i + 1 < length-1) {
            if (input[i + 1] == 0x5E) {
                result.push_back(0x7E);
                i += 2;
            }else if (input[i + 1] == 0x5D) {
                result.push_back(0x7D);
                i += 2;
            }else{
                result.push_back(input[i]);
                ++i;
            }
        }else{
            result.push_back(input[i]);
            ++i;
        }
    }
    result.push_back(input[length-1]);
    return result;
}

//进行校验
bool calculateXORChecksum(const std::vector<unsigned char>& data) {
    if (data.size() < 2) return false;   // 至少包含帧头和校验位
    char checksum = 0;
    // 计算到倒数第二个字节(校验位前)
    for (size_t i = 0; i < data.size() - 1; i++) {
        checksum ^= data[i];
    }
    return checksum == data.back();
}

// 根据链路地址存储数据，8种链路地址对应8个存储位置
std::map<uint8_t, ReceivedFrame> linkAddressData;
// 程序运行状态控制
std::atomic<bool> running(true);
std::mutex linkDataMutex;
// 定义8种有效的链路地址
const uint8_t VALID_LINK_ADDRESSES[] = {0x07, 0x0F, 0x17, 0x1F, 0x0B, 0x13, 0x1B, 0x23};
const char* LINK_ADDRESS_NAMES[] = {"北", "东", "南", "西", "东北", "东南", "西南", "西北"};
const int VALID_LINK_ADDRESS_COUNT = 8;
// 函数声明
ReceivedFrame parseFrame(const std::vector<unsigned char>& data);
void storeDataByLinkAddress(const std::vector<unsigned char> &data,const ReceivedFrame& frame);
void timerThread();

// 检查链路地址是否有效
bool isValidLinkAddress(uint8_t linkAddr) {
    for (int i = 0; i < VALID_LINK_ADDRESS_COUNT; ++i) if (linkAddr == VALID_LINK_ADDRESSES[i]) return true;
    return false;
}

// 获取链路地址对应的名称
const char* getLinkAddressName(uint8_t linkAddr) {
    for (int i = 0; i < VALID_LINK_ADDRESS_COUNT; ++i) if (linkAddr == VALID_LINK_ADDRESSES[i]) return LINK_ADDRESS_NAMES[i];
    return "未知";
}

const char* SERVER_IP_radar = "11.84.227.138";
const int SERVER_PORT_radar = 1235;
const int BUF_SIZE = 2048;

// 每个客户端连接的处理线程：从TCP流按0x7E边界切分出完整帧，逐帧处理
void clientHandler(int client_sock, sockaddr_in) {
    const int BUF_SIZE = 2048;
    char buffer[BUF_SIZE];
    std::vector<unsigned char> streamBuffer;
    streamBuffer.reserve(4096);
    auto findByte = [](const std::vector<unsigned char>& buf, unsigned char value, size_t startIndex) -> long long {
        for (size_t i = startIndex; i < buf.size(); ++i) {
            if (buf[i] == value) return static_cast<long long>(i);
        }
        return -1;
    };
    while (running) {
        ssize_t n = recv(client_sock, buffer, BUF_SIZE, 0);
        if (n <= 0) break;
        streamBuffer.insert(streamBuffer.end(), (unsigned char*)buffer, (unsigned char*)buffer + n);
        while (true) {
            long long startIdx = findByte(streamBuffer, 0x7E, 0);
            if (startIdx < 0) {
                streamBuffer.clear();// 没有起始符，丢弃前导噪声
                break;
            }
            if (startIdx > 0) streamBuffer.erase(streamBuffer.begin(), streamBuffer.begin() + startIdx);
            long long endIdx = findByte(streamBuffer, 0x7E, 1);
            if (endIdx < 0) break;
            std::vector<unsigned char> rawFrame(streamBuffer.begin(), streamBuffer.begin() + endIdx + 1);
            streamBuffer.erase(streamBuffer.begin(), streamBuffer.begin() + endIdx + 1);
            auto replaced = replaceBytes_radar((const char*)rawFrame.data(), rawFrame.size());
            if (!calculateXORChecksum(replaced)) {
                std::string prop= vectorToHexString(replaced);
                //logger.log(Logger::INFO,"校验失败:"+prop);
                continue;}
            // 解析前过滤：仅处理 op=0x82 且 obj=0x56 的帧
            if (replaced.size() < 10) continue;
            uint8_t opType = replaced[3];
            uint8_t objId = replaced[4];
            if (!(opType == 0x82 && objId == 0x56)) {
//                std::cout << "[网络] 丢弃非目标帧: op=0x" << std::hex << (int)opType
//                          << ", obj=0x" << (int)objId << std::dec << std::endl;
                continue;
            }
            ReceivedFrame parsed = parseFrame(replaced);
//            std::cout << "[网络] 成功解析一帧: link=0x" << std::hex << (int)parsed.link_address << std::dec
//                      << ", lanes=" << (int)parsed.laneCount << std::endl;
            storeDataByLinkAddress(replaced,parsed);
        }
    }
    close(client_sock);
    std::cout<<"exit get"<<endl;
}

// 根据链路地址存储数据
void storeDataByLinkAddress(const std::vector<unsigned char> &data,const ReceivedFrame& frame) {
    std::lock_guard<std::mutex> lock(linkDataMutex);
    uint8_t linkAddr = frame.link_address;
    // 检查链路地址是否在有效范围内
    if (!isValidLinkAddress(linkAddr)) {
        std::cout << "[storeDataByLinkAddress] 无效链路地址: 0x" << std::hex << (int)linkAddr << std::dec << std::endl;
        return;
    }
    // 仅当满足特定消息类型且车道数据非空时才覆盖
    if (!(frame.operation_type == 0x82 && frame.object_id == 0x56)) {
        std::cout << "[接收] 忽略非目标消息: op=0x" << std::hex << (int)frame.operation_type
                  << ", obj=0x" << (int)frame.object_id << std::dec << std::endl;
        return;
    }
    if (frame.laneData.empty()) {
        //std::cout << "[接收] 忽略空车道数据: link=0x" << std::hex << (int)linkAddr << std::dec << std::endl;
        return;
    }
    if(frame.laneData.size()<=0){
        return;
    }
    int timelog1= static_cast<int>(frame.timestamp[0]) | (static_cast<int>(frame.timestamp[1])<<8) |(static_cast<int>(frame.timestamp[2])<<16) |(static_cast<int>
            (frame.timestamp[3])<<24);
    std::string timelog2= intSecondsToDateString(timelog1, true);


    linkAddressData[linkAddr] = frame;    // 存储最新数据（覆盖旧数据）
    // 打印存储时间与车道详细信息
    std::string record_acc= vectorToHexString(data);
    int link_addr=int(frame.link_address);


    //logger.log(Logger::INFO,"数据时间:"+timelog2+":  "+record_acc);
    uint32_t ts = (uint32_t)frame.timestamp[0] | ((uint32_t)frame.timestamp[1] << 8) | ((uint32_t)frame.timestamp[2] << 16) | ((uint32_t)frame.timestamp[3] << 24);
    time_t timestamp = static_cast<time_t>(ts);
    char timebuf[64];
#if defined(_WIN32) || defined(_WIN64)
    ctime_s(timebuf, sizeof(timebuf), &timestamp);
#else
    ctime_r(&timestamp, timebuf);
#endif
    // 统一去掉末尾换行，便于单行输出
    if (std::strlen(timebuf) > 0 && timebuf[std::strlen(timebuf) - 1] == '\n') {
        timebuf[std::strlen(timebuf) - 1] = '\0';
    }
    const char* dirName = getLinkAddressName(linkAddr);


    for (size_t i = 0; i < frame.laneData.size(); ++i) {
        const Lane& lane = frame.laneData[i];
        // std::cout << "  车道#" << (int)lane.laneNum
        //           << ": 占有率=" << (int)lane.spaceOccupancy << "%"
        //           << ", 平均速度=" << (int)lane.avgSpeed << "km/h"
        //           << ", 通道车辆数=" << (int)lane.channelCarCount
        //           << ", 排队长度=" << (int)lane.LaneQueueLength << "m"
        //           << ", 头部位置=" << (int)lane.carHeadPos
        //           << ", 头部速度=" << (int)lane.carHeadSpeed
        //           << ", 尾部位置=" << (int)lane.carRearPos
        //           << ", 尾部速度=" << (int)lane.carRearSpeed
        //           << std::endl;
    }
}

// parseFrame 解析数据帧
//lpy update去掉引用
ReceivedFrame parseFrame(const std::vector<unsigned char> &data) {
    ReceivedFrame frame;
    if (data.size() < 13) return frame; // 粗略判断
    frame.start = data[0];
    frame.link_address = data[1];
    frame.protocol_ver = data[2];
    frame.operation_type = data[3];
    frame.object_id = data[4];
    // 小端解析时间戳，存为uint8_t[4]
    for (int i = 0; i < 4; ++i) frame.timestamp[i] = data[5 + i];
    frame.laneCount = data[9];
    size_t offset = 10;
    //frame.laneData.clear();
    for (int i = 0; i < frame.laneCount && offset + 13 <= data.size() - 2; ++i) {
        Lane lane;
        lane.laneNum = data[offset];
        lane.LaneQueueLength = data[offset+1];
        lane.headLength = data[offset+2];
        lane.rearLength = data[offset+3];
        lane.channelQueueLength = data[offset+4];
        lane.channelCarCount = data[offset+5];
        lane.spaceOccupancy = data[offset+6];
        lane.avgSpeed = data[offset+7];
        lane.distribution = data[offset+8];
        lane.carHeadPos = data[offset+9];
        lane.carHeadSpeed = data[offset+10];
        lane.carRearPos = data[offset+11];
        lane.carRearSpeed = data[offset+12];
        frame.laneData.push_back(lane);
        offset += 13;
    }
    frame.checksum = data[data.size()-2];
    frame.end = data[data.size()-1];
    for (size_t i = 0; i < frame.laneData.size(); ++i) {
        const Lane& lane = frame.laneData[i];
    }
    return frame;
}

// TCP服务端主线程
void receiveThread() {
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        std::cerr << "socket creation failed\n";
        return;
    }
    sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(1235);
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    if (bind(server_sock, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0) {
        std::cerr << "bind failed\n";
        close(server_sock);
        return;
    }
    if (listen(server_sock, 10) < 0) {
        std::cerr << "listen failed\n";
        close(server_sock);
        return;
    }
    std::cout << "[服务器] 监听端口 " << ntohs(servaddr.sin_port) << " 成功" << std::endl;
    while (running) {
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        if (client_sock < 0) {
            std::cerr << "accept failed\n";
            continue;
        }
        char addrbuf[64];
        std::cout << "[服务器] 新连接: " << inet_ntop(AF_INET, &client_addr.sin_addr, addrbuf, sizeof(addrbuf))
                  << ":" << ntohs(client_addr.sin_port) << std::endl;
        std::thread(clientHandler, client_sock, client_addr).detach();
    }
    close(server_sock);
    std::cout<<"exit listen"<<endl;
}

// 计算车道详细占用率的函数
std::vector<float> calculateAvgOccupancy(const std::vector<std::vector<int>>& dirGroups, const std::vector<std::vector<std::vector<int>>>& laneGroups){
    std::vector<float> results;
    // 入口诊断：确认函数被调用及入参尺寸
    std::lock_guard<std::mutex> lock(linkDataMutex); // 确保线程安全
    if (linkAddressData.empty()) {
        //std::cout << "[占有率计算] 提示: 尚未接收到任何方向的数据 (linkAddressData 为空)" << std::endl;
    }
    for (const auto& entry : linkAddressData) {
        uint8_t linkAddr = entry.first;
        const ReceivedFrame& frame = entry.second;
        const char* dirName = getLinkAddressName(linkAddr);
        uint32_t ts = (uint32_t)frame.timestamp[0] | ((uint32_t)frame.timestamp[1] << 8) | ((uint32_t)frame.timestamp[2] << 16) | ((uint32_t)frame.timestamp[3] << 24);
        time_t timestamp = static_cast<time_t>(ts);
        char timebuf[64];
        ctime_r(&timestamp, timebuf);
        timebuf[strlen(timebuf)-1] = '\0'; // 去掉换行符
        //std::cout << "  时间戳: " << timebuf << std::endl;
        // 打印该方向当前解析到的车道号列表
        /*std::ostringstream laneNumsOss;
        laneNumsOss << "[方向车道号] link=0x" << std::hex << (int)linkAddr << std::dec
                    << " (" << dirName << ") lanes={";
        for (size_t li = 0; li < frame.laneData.size(); ++li) {
            laneNumsOss << (int)frame.laneData[li].laneNum;
            if (li + 1 < frame.laneData.size()) laneNumsOss << ",";
        }
        laneNumsOss << "}";*/

        for (size_t idx = 0; idx < frame.laneData.size(); ++idx) {
            const Lane& lane = frame.laneData[idx];
            // std::cout << "  车道[" << idx << "] (车道号:" << static_cast<int>(lane.laneNum) << ");"
            //           << "空间占有率:" << static_cast<int>(lane.spaceOccupancy) << "%;"
            //           << "平均速度:" << static_cast<int>(lane.avgSpeed) << "km/h;"
            //           << "通道车辆数:" << static_cast<int>(lane.channelCarCount) << ";"
            //           << "排队长度:" << static_cast<int>(lane.LaneQueueLength) << "m;"
            //           << std::endl;
        }
    }
    for (size_t i = 0; i < dirGroups.size(); ++i) {
        double totalOccupancy = 0.0;
        int totalLanes = 0;
        for (size_t j = 0; j < dirGroups[i].size(); ++j) {
            int dirIndex = dirGroups[i][j];
            if (dirIndex < 0 || dirIndex >= VALID_LINK_ADDRESS_COUNT) continue;
            uint8_t linkAddr = VALID_LINK_ADDRESSES[dirIndex];
            auto frameIt = linkAddressData.find(linkAddr);
            if (frameIt == linkAddressData.end()) continue;
            const auto& frame = frameIt->second;
            const auto& laneNums = laneGroups[i][j];
            for (int laneNum : laneNums) {
                for (const Lane& lane : frame.laneData) {
                    if (lane.laneNum == static_cast<uint8_t>(laneNum)) {
                        totalOccupancy += lane.spaceOccupancy;
                        totalLanes++;
                        break;
                    }
                }
            }
        }
        // 打印每组的计算汇总，便于在仅看到时间戳时定位问题
        /*if (totalLanes == 0) {
            std::ostringstream miss;
            miss << "[占有率计算] 组" << i << " 无命中车道。检查映射: ";
            for (size_t j = 0; j < dirGroups[i].size(); ++j) {
                int dirIndex = dirGroups[i][j];
                if (dirIndex < 0 || dirIndex >= VALID_LINK_ADDRESS_COUNT) {
                    miss << "(dirIndex=" << dirIndex << " 无效) ";
                    continue;
                }
                uint8_t linkAddr = VALID_LINK_ADDRESSES[dirIndex];
                miss << "[dirIndex=" << dirIndex << ", link=0x" << std::hex << (int)linkAddr << std::dec << ", lanes=";
                miss << "{";
                const auto& laneNums = laneGroups[i][j];
                for (size_t k = 0; k < laneNums.size(); ++k) {
                    miss << laneNums[k];
                    if (k + 1 < laneNums.size()) miss << ",";
                }
                miss << "}] ";
            }
            std::cout << miss.str() << std::endl;

            // 额外打印当前方向已接收到的所有车道数据，辅助排查
//            for (size_t j = 0; j < dirGroups[i].size(); ++j) {
//                int dirIndex = dirGroups[i][j];
//                if (dirIndex < 0 || dirIndex >= VALID_LINK_ADDRESS_COUNT) continue;
//                uint8_t linkAddr = VALID_LINK_ADDRESSES[dirIndex];
//                auto frameIt2 = linkAddressData.find(linkAddr);
//                if (frameIt2 == linkAddressData.end()) {
//                    std::cout << "[无命中详情] 组" << i << ": link=0x" << std::hex << (int)linkAddr << std::dec << " 暂无数据" << std::endl;
//                    continue;
//                }
//                const auto& frame2 = frameIt2->second;
//                std::cout << "[无命中详情] 组" << i << ": link=0x" << std::hex << (int)linkAddr << std::dec
//                          << " (" << getLinkAddressName(linkAddr) << ")"
//                          << ", 车道数=" << (int)frame2.laneCount
//                          << ", 已解析车道数=" << frame2.laneData.size() << std::endl;
//                for (const Lane& lane2 : frame2.laneData) {
//                    std::cout << "  车道#" << (int)lane2.laneNum
//                              << ": 占有率=" << (int)lane2.spaceOccupancy << "%"
//                              << ", 平均速度=" << (int)lane2.avgSpeed << "km/h"
//                              << ", 通道车辆数=" << (int)lane2.channelCarCount
//                              << ", 排队长度=" << (int)lane2.LaneQueueLength << "m"
//                              << std::endl;
//                }
//            }
        } else {
            double avg = totalOccupancy / totalLanes;
            std::cout << "[占有率计算] 组" << i << ": 命中车道数=" << totalLanes << ", 平均占有率=" << avg << std::endl;
        }*/
        results.push_back(totalLanes > 0 ? totalOccupancy / totalLanes : 0.0);
    }
    //std::cout << "[占有率计算] 结果条目数=" << results.size() << std::endl;
    return results;
}


//int main() {
//    // 启动TCP接收线程
//    std::thread receiver(receiveThread);
//    receiver.detach();
//
//    // 启动计算线程
//    std::thread calculator(calculationThread);
//    calculator.detach();
//
//    // 主线程等待退出信号
//    std::cout << "所有线程已启动，按Enter键退出程序..." << std::endl;
//    std::cin.get();
//    // 通知所有线程停止
//    running = false;
//    return 0;
//}

