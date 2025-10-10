//
// Created by 87293 on 2025/7/7.
//



#include "signalFunc.h"





//得到信号机运行状态数据

int main() {

    RequestSignal statusRes;
    statusRes.operationType=0x80;
    statusRes.objectId[0]=0x0101 & 0xFF;
    statusRes.objectId[1]=(0x0101>>8)& 0xFF;
    setSignalStatus(statusRes,110106,101);

    RequestSignal lightRes;
    lightRes.operationType=0x87;
    lightRes.objectId[0]=0x0103& 0xFF;
    lightRes.objectId[1]=(0x0103>>8)& 0xFF;
    setSignalStatus(lightRes,110106,101);

    RequestSignal stepRes;
    stepRes.operationType=0x80;
    stepRes.objectId[0]=0x0301 & 0xFF;
    stepRes.objectId[1]=(0x0301>>8)& 0xFF;
    setSignalStatus(stepRes,110106,101);

    uint8_t ops[3]={0xFF,0x11,0x00};
//    int k=0;
//    std::vector<unsigned char> outputs;
//    for(;k<3;k++){
//        std::vector<unsigned char> controlRes=getControlQueset(ops[k]);
//        outputs.insert(outputs.end(),controlRes.begin(),controlRes.end());
//    }
//    std::vector<unsigned char> controlRes=getControlQueset(ops[k]);





    //测试请求的代码
  /*  char x[35];
    std::cout << "打印新版请求"  << std:: endl;
    memcpy(x,&statusRes,35);



    std::vector<unsigned char> temp;
    temp  = getRequestSignalStatus();
    std::cout << "____________________"  << std:: endl;
    char sendData[35];
    for (int i=0;i<35;i++){
        sendData[i]=temp[i];

    }*/



    int client_socket;
    struct sockaddr_in server_address, client_address;
    unsigned char buffer[BUFFER_SIZE];
    struct timeval timeout;
    // 创建UDP套接字
    if ((client_socket = socket(AF_INET, SOCK_DGRAM, 0)) == -1) {
        perror("Socket creation failed");
        return -1;
    }

    memset(&server_address, 0, sizeof(server_address));
    memset(&client_address, 0, sizeof(client_address));

    // 设置服务器地址信息
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(SERVER_PORT);
    if (inet_pton(AF_INET, SERVER_IP, &server_address.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        return -1;
    }

    // 绑定客户端地址和端口
    client_address.sin_family = AF_INET;
    client_address.sin_addr.s_addr = INADDR_ANY;
//    client_address.sin_port = htons(CLIENT_PORT);

    if (bind(client_socket, (const struct sockaddr *)&client_address, sizeof(client_address)) < 0) {
        perror("Bind failed");
        close(client_socket);
        return -1;
    }
    timeout.tv_sec = TIMEOUT_SECONDS;  // 5秒
    timeout.tv_usec = 0;               // 微秒部分为
    if (setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Setsockopt failed");
        close(client_socket);
        return -1;
    }



    while (true) {
/*        getFinalRequest(controlSet);
        std::vector<char>status_temp=escapeStructBytes(statusRes);
        char statusR[status_temp.size()];
        for(int i=0;i<status_temp.size();i++){
            statusR[i]=status_temp[i];
        }
        memcpy(statusR,&status_temp,status_temp.size());*/
//        getFinalRequest(statusRes);
        std::string message;
        std::cout << "Enter message to send (or 'exit' to quit): ";
        std::getline(std::cin, message);
        if (message == "exit") {
            break;
        }
//        printf("控制方式%02X\n",ops[k]);
//

//        k++;
//        auto a=controlRes.data();
//        for(int i=0;i<controlRes.size();i++){
//            printf("%02X\t",a[i]);
//        }
//        std::cout << "end"  << std:: endl;
        if(message=="3"){
            std::vector<unsigned char> controlRes3=getControlQueset(0x00);
            std::cout << "结束手动控制"  << std:: endl;
            auto a=controlRes3.data();
            printf("打印{");
            for(int i=0;i<controlRes3.size();i++){
                printf("%02X\t",a[i]);
            }
            std::cout << "end"  << std:: endl;
            if (sendto(client_socket, controlRes3.data(), controlRes3.size(), 0,
                       (const struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
                perror("Send failed");
                continue;
            }
            uint32_t now=static_cast<uint32_t>(time(nullptr));
            std::string utcTimeString = uint32ToUtcTime(now);
            std::cout << "发送2的UTC Time: " << utcTimeString << std::endl;
            for(int k=0;k<10;k++){
                socklen_t len1 = sizeof(server_address);
                ssize_t bytes_received1 = recvfrom(client_socket, buffer, BUFFER_SIZE, 0,
                                                   (struct sockaddr *)&server_address, &len1);
                std::vector<unsigned char> c= unescapeData(buffer,bytes_received1);


                std::cout << "-------------------------------"  << std:: endl;
            }

        }else if(message=="2"){
            std::vector<unsigned char> controlRes2=getControlQueset(0x02);
            std::cout << "开始手动控制"  << std:: endl;
            auto a=controlRes2.data();
            printf("打印{");
            for(int i=0;i<controlRes2.size();i++){
                printf("%02X\t",a[i]);
            }
            std::cout << "end"  << std:: endl;
            if (sendto(client_socket, controlRes2.data(), controlRes2.size(), 0,
                       (const struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
                perror("Send failed");
                continue;
            }



        }else if(message=="1"){
            std::vector<unsigned char> controlRes1=getControlQueset(0xFF);
            auto a=controlRes1.data();
            printf("进入手动控制\n打印{");
            for(int i=0;i<controlRes1.size();i++){
                printf("%02X\t",a[i]);
            }
            std::cout << "end"  << std:: endl;
            if (sendto(client_socket, controlRes1.data(), controlRes1.size(), 0,
                       (const struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
                perror("Send failed");
                continue;
            }
        }else{
            //lightstatus发送
//            std::cout << "--------------------"  << std:: endl;
            getFinalRequest(lightRes);
            std::vector<unsigned char>ligq=escapeStructBytes(lightRes);
            if (sendto(client_socket, ligq.data(), ligq.size(), 0,
                       (const struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
                perror("Send failed");
                continue;
            }
//            socklen_t len1 = sizeof(server_address);
//            for(int k=0;k<5;k++){
//                ssize_t bytes_received1 = recvfrom(client_socket, buffer, BUFFER_SIZE, 0,
//                                                   (struct sockaddr *)&server_address, &len1);
//                std::vector<unsigned char> c= unescapeData(buffer,bytes_received1);
//
//                unsigned char tt1[c.size()];
//                memcpy(tt1,c.data(),c.size());
//                parseLightStatus(tt1,c.size());
//                std::cout << "-------------------------------"  << std:: endl;
//            }
            socklen_t len1 = sizeof(server_address);
            while (true){
                std::cout << "进入循环"  << std:: endl;
                ssize_t bytes_received1 = recvfrom(client_socket, buffer, BUFFER_SIZE, 0,
                                                   (struct sockaddr *)&server_address, &len1);
                std::vector<unsigned char> c= unescapeData(buffer,bytes_received1);
                parseLightStatus(c,bytes_received1);

            }

            continue;
        }







        // 发送消息到服务器
//        if (sendto(client_socket, getRequestSignalStatus(), 35, 0,
//                   (const struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
//            perror("Send failed");
//            continue;
//        }

//        memset(buffer,0,BUFFER_SIZE);
        std::cout << "send success"  << std:: endl;
        socklen_t len = sizeof(server_address);

        // 接收服务器的响应

        ssize_t bytes_received = recvfrom(client_socket, buffer, BUFFER_SIZE, 0,
                                              (struct sockaddr *)&server_address, &len);

        if (bytes_received < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK){
                std::cout << "接收不到数据"  << std:: endl;
            }

            continue;
        }

        buffer[bytes_received] = '\0'; // Null-terminate the received data
        printf("接受成功:");
        std::cout << bytes_received  << std:: endl;
//        printf("未替换{");
//        for(int m=0;m<bytes_received;m++){
//            printf("%02X\t",buffer[m]);
//        }
//        std::cout << "}"  << std:: endl;
        std::vector<unsigned char> b= unescapeData(buffer,bytes_received);
//        printf("替换后{");
//        for(int m=0;m<b.size();m++){
//            printf("%02X\t",b[m]);
//        }
        std::cout << ""  << std:: endl;
        std::cout << "接受长度"  << b.size()<<std:: endl;

        unsigned char tt[b.size()];
//        std::cout << "发送长度:"  << controlRes.size()<< std:: endl;
        memcpy(tt,b.data(),b.size());

        if(checkByte(tt,sizeof (tt))){
            std::cout << "校验成功"  << std:: endl;
        }else{
            printBuffer(tt, sizeof(tt));
        }
        //jeiix
        isSetSuccess(b,b.size());
        continue;
//        std::this_thread::sleep_for(std::chrono::milliseconds(3000));

    }

    close(client_socket);
    return 0;
}






