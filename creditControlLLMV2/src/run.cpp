//
// Created by 87293 on 2025/7/24.
//
#include "signalFunc.h"
#include "llmModel.h"
#include "Logger.h"
#include "llmModelV2.h"
#include "radar_server.cpp"
using namespace std;
//全局变量
UdpClient client1("11.84.227.130",35102);
auto current_control_time = std::chrono::high_resolution_clock::now();
auto last_control_time = std::chrono::high_resolution_clock::now();
auto control_delta_time = std::chrono::duration_cast<std::chrono::seconds>(
        current_control_time - last_control_time
).count();
auto start = std::chrono::high_resolution_clock::now();
auto end1 = std::chrono::high_resolution_clock::now();
auto continue_time = std::chrono::duration_cast<std::chrono::seconds>(end1 - start).count();
int min_delta_time = 16;
int max_delta_time = 50;
int llm_index=0;
std::mutex mtx1;
std::mutex mtx2;
std::mutex mtx3;
LlmModel model1=LlmModel();
LlmModelV2 model2=LlmModelV2();
//LlmModel model2=LlmModel();
//LlmModel model3=LlmModel();
std::string getCurrentTimeFormatted() {
    auto now = std::chrono::system_clock::now();
    auto nowTimeT = std::chrono::system_clock::to_time_t(now);
    std::tm *localTime = std::localtime(&nowTimeT);

    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localTime);
    return std::string(buffer);
}
int llmInfer_1(string timetime,int current_phase_num, int current_phase_time_number, const std::vector<int>&phase_order_numbers, int last_phase_num, int next_phase_num, const std::vector<float>& occupancy_datas){
    std::lock_guard<std::mutex> lock(mtx1);
    string current_times=getCurrentTimeFormatted();
    int llm_result=model1.llm_decision(current_phase_num,current_phase_time_number,phase_order_numbers,last_phase_num,next_phase_num,occupancy_datas);
    //std::cout << current_times<<"模型1:"  <<continue_time <<std:: endl;
    if ((llm_result==0&&control_delta_time >= min_delta_time&&continue_time>=min_delta_time)||(continue_time>=max_delta_time&&control_delta_time > min_delta_time)){
        std::cout << "=====/n=====/n----- EXECUTION 1 -----/n===    ==/n====="  << std:: endl;
        //client1.controlSignal();  // 手动切换相位
        last_control_time = current_control_time;  // 更新手控时间戳
    }
    string current_times2=getCurrentTimeFormatted();
    std::cout << "传入时间:"<<timetime  << current_times<<"   模型1:"  <<continue_time << "后续时间"<<current_times2<<std:: endl;
    return  llm_result;
}
int llmInfer_2(string timetime,int current_phase_num, int current_phase_time_number, const std::vector<int>&phase_order_numbers, int last_phase_num, int next_phase_num, const std::vector<float>& occupancy_datas){
    std::lock_guard<std::mutex> lock(mtx2);
    string current_times=getCurrentTimeFormatted();
    int llm_result=model2.llm_decision(current_phase_num,current_phase_time_number,phase_order_numbers,last_phase_num,next_phase_num,occupancy_datas);

    if ((llm_result==0&&control_delta_time >= min_delta_time&&continue_time>=min_delta_time)||(continue_time>=max_delta_time&&control_delta_time > min_delta_time)){
        std::cout << "=====/n=====/n----- EXECUTION 2-----/n==     ===/n====="  << std:: endl;
        //client1.controlSignal();  // 手动切换相位
        last_control_time = current_control_time;  // 更新手控时间戳
    }
    string current_times2=getCurrentTimeFormatted();
    std::cout <<"传入时间:"<<timetime  << current_times<<"模型2:"  <<continue_time << "后续时间"<<current_times2<<std:: endl;
    return  llm_result;

}
int llmInfer_3(int current_phase_num, int current_phase_time_number, const std::vector<int>&phase_order_numbers, int last_phase_num, int next_phase_num, const std::vector<float>& occupancy_datas){
    std::lock_guard<std::mutex> lock(mtx3);
    int llm_result=model2.llm_decision(current_phase_num,current_phase_time_number,phase_order_numbers,last_phase_num,next_phase_num,occupancy_datas);
    std::cout << "模型3:"  <<continue_time <<std:: endl;
    if ((llm_result==0&&control_delta_time >= min_delta_time&&continue_time>=min_delta_time)||(continue_time>=max_delta_time&&control_delta_time > min_delta_time)){
        std::cout << "=====/n=====/n----- EXECUTION 3-----/n=====/n====="  << std:: endl;
        //client1.controlSignal();  // 手动切换相位
        last_control_time = current_control_time;  // 更新手控时间戳
    }
    return  llm_result;
}
void calcaulateGreenTime(UdpClient *client2){
    Logger logger2("../logs/greentime.log");
    std::this_thread::sleep_for(std::chrono::seconds(2));
    std::cout << "---------------开始-------------" << std::endl;
    //修改了当前相阶段的计算，绿闪不算
    int current_phase;
    //计算绿损时间
    int greenLossTime=0;
    //用来记录绿损时间
    auto currentGreenLoss= std::chrono::high_resolution_clock::now();
    //前一次绿损时间
    auto frontGreenLoss= std::chrono::high_resolution_clock::now();
    //用来判断是否同一个相阶
    bool firstAppear= false;
    //记录一个阶段内的绿损时间
    int temp_green_time=0;
    int last_phaseV2=-3;
    float last_occu=1.1;
    while (running){
        
        current_phase= client2->getCurrentPhase();
        if (current_phase==0){
            last_phaseV2=current_phase;
            std::this_thread::sleep_for(std::chrono::seconds(1));
            continue;
        }

        //不是方案2，3的话注释
        if (current_phase==1){
            current_phase=2;
        }else if(current_phase==2){
            current_phase=1;
        }
        if (current_phase!=last_phaseV2){
            firstAppear= true;

        }
        current_phase=current_phase-1;
        std::vector<float> occupancy=calculateAvgOccupancy(client2->lane_dir, client2->lane_releative);

        std::string propmtstr="";
        propmtstr+="空间占有率:{";
        for (auto k:occupancy){
            propmtstr+=std::to_string(k)+";";
        }
        propmtstr+="}";
        if(occupancy[current_phase]<=0.0001){

            currentGreenLoss= std::chrono::high_resolution_clock::now();
            if(firstAppear){
                //std::cout << "第一次出现，开始计时" << std::endl;
                logger2.log(Logger::INFO,"相位"+std::to_string(current_phase)+"第一次出现:"+propmtstr);
                frontGreenLoss=std::chrono::high_resolution_clock::now();
                firstAppear= false;
            }else if(!firstAppear && last_phaseV2==current_phase+1){
                logger2.log(Logger::INFO,"相位"+std::to_string(current_phase)+"出现绿损:"+propmtstr);
//                std::cout << "当前相阶:"<<current_phase<<" 空间占有率[";
//                for (auto k:occupancy){
//                    std::cout <<"    "<< float(k) << "     ";
//                }
//                std::cout<<"]"<<std::endl;
                temp_green_time=std::chrono::duration_cast<std::chrono::seconds>(currentGreenLoss - frontGreenLoss).count();
                //std::cout << "计算当前绿损:" <<temp_green_time <<std::endl;
                greenLossTime=greenLossTime+temp_green_time;
                //std::cout<< "总的绿损:"<< greenLossTime <<std::endl;
                logger2.log(Logger::INFO,"总绿损时间:"+std::to_string(greenLossTime));
                frontGreenLoss=std::chrono::high_resolution_clock::now();

            }
        }else{
            firstAppear= true;
        }
        last_phaseV2=current_phase+1;
        last_occu=occupancy[current_phase];
        if(last_occu<0.0001){
            last_occu=0.00000001;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    std::cout<<"end greenloss"<<endl;

}
char getch() {
    termios oldt, newt;
    char ch;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}
void llmthread(){
//    ---日志记录---
    Logger logger("../logs/1.log");
    cout <<"start"<<endl;
//---启动雷视通信线程---
    std::thread receiver(receiveThread);
    cout <<"start join"<<endl;
    //receiver.join();
    cout <<"start receiver"<<endl;
    //---启动与信号机的通信---

	//client1.set_scheme_paras();
    client1.set_scheme_paras("yizelukou");  // 设置相位方案参数  "大灰厂路口" "西局南街路口"
    std::thread query_lights(&UdpClient::queryLight, &client1);
    
    //发送心跳
    std::thread send_heart(&UdpClient::heartbeat, &client1);
    

    client1.queryStep();
    //进入手动控制
    //client1.enterControl();

    //启动绿损计算
    //std::thread greenloss_t(calcaulateGreenTime,&client1);


//    ---模型部分---
//    LlmModel model1=LlmModel();
    //模型推理结果0，1
    int llmres;

//    ---相位相关参数初始化---
    //默认相位顺序
    std::vector<int> phaser_order={0,1};
//  上一个相位
    int last_phase;
//    当前相位
    int current_phase;
    //    当前相位持续时间
    //int continue_time=0;
    //每个相阶的总时间长度
    std::vector<int> sumTime;
    for(auto querys:client1.query_id){
        sumTime.push_back(client1.calculateTimeLength(querys));
    }
  
    for (auto tm:sumTime){
        std::cout << "周期总时间"<< tm<< std::endl;
    }
//    sumTime = {28,31,33};
    //当前相位剩余时间
    int current_remain_time=0;
//    与上次手控间隔时间
    auto last_control_time = std::chrono::high_resolution_clock::now();

    int last_phaseV2=-3;
    //    手控间隔最短时间


//    =====开始循环=====
    while (running){
//        根据实际时间段匹配配时方案
        //std::cout << "第一次出现，开始计时" << std::endl;
        auto run_start=std::chrono::high_resolution_clock::now();
        client1.set_scheme_paras("yizelukou");  // 设置相位方案参数  "大灰厂路口" "西局南街路口"


//        获取实时交通状态
//获取当前相位的行人灯  返回bool 查询是否有行人灯亮起
        bool has_pedestrain = client1.has_Pedestrian_light();
        if(has_pedestrain){
            min_delta_time = 10+4+2+15;  // 行闪3+黄灯4+全红2+最小绿10=26  // gaofengqi min_green = 10;   difengqimin_freen = 8
        } else{
            min_delta_time = 10+2+15;  // 黄灯4+全红2+最小绿10=16
        }
        //获取当前相位
        current_phase= client1.getCurrentPhase();

        end1=std::chrono::high_resolution_clock::now();

        if (current_phase==0){
            std::cout << "当前不属于任何相阶"  << std:: endl;
            std::this_thread::sleep_for(std::chrono::seconds(1));
            last_phaseV2=current_phase;
            continue;
        }

        if (current_phase!=last_phaseV2){
            start=std::chrono::high_resolution_clock::now();
        }
        current_phase=current_phase-1;
        //获取下一个相位
        int next_phase=current_phase+1;
        if(next_phase>=client1.signal_scheme.size()){
            next_phase=0;
        }
        int temp_phase=last_phase+1; // ?
//获取上一相位
        last_phase=current_phase-1;
        if(last_phase<0){
            last_phase=client1.signal_scheme.size()-1;
        }


        continue_time=std::chrono::duration_cast<std::chrono::seconds>(end1 - start).count();
        current_remain_time=sumTime[current_phase]-continue_time;
        if (continue_time<0){
            std::cout << "持续时间或者剩余时间为负数:" << current_phase<<";;"<<current_remain_time<< ";;"<<sumTime[current_phase] <<std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(1));
            last_phaseV2=current_phase+1;
            continue;
        }
        last_phaseV2=current_phase+1;

        //获取当前空间占有率
        std::vector<float> occupancy=calculateAvgOccupancy(client1.lane_dir, client1.lane_releative);
        //std::cout << "第一次出现，开始计时" << std::endl;
        string timetime=getCurrentTimeFormatted();
//        llmres=model1.llm_decision(current_phase,continue_time,phaser_order,last_phase,next_phase,occupancy);
        if(llm_index==0){
            thread infer1(llmInfer_1,timetime,current_phase,continue_time,phaser_order,last_phase,next_phase,occupancy);
            infer1.detach();
            llm_index+=1;
        }
        else if(llm_index==1){
            thread infer2(llmInfer_2,timetime,current_phase,continue_time,phaser_order,last_phase,next_phase,occupancy);
            infer2.detach();
            llm_index=0;
        }



//        else if(llm_index==3){
//            thread infer3(llmInfer_3,current_phase,continue_time,phaser_order,last_phase,next_phase,occupancy);
//            infer3.detach();
//            llm_index=0;
//        }

//        计算手控间隔
        current_control_time = std::chrono::high_resolution_clock::now();
        control_delta_time = std::chrono::duration_cast<std::chrono::seconds>(
                current_control_time - last_control_time
        ).count();
        //        手控保护--->1.模型控制结果为int(0)   2.当前剩余时间>11s(黄灯4s 全红2s 思考4s)  3. 与上次切换动作间隔 s(黄灯4+全红2+最小绿)。

		    //if ((llmres==0&&control_delta_time >= 15&&continue_time>=15)||(continue_time>=50&&control_delta_time > 15))


//        打印本次决策信息
      /*  std::string propmtstr="相位顺序:{";
        for (auto k:phaser_order){
            propmtstr+=std::to_string(k);
        }
        propmtstr+="}   ";
        propmtstr+="当前阶段"+ std::to_string(current_phase)+"  ";
        propmtstr+="持续时间:"+std::to_string(continue_time)+"  ";
        propmtstr+="上一个相位:"+std::to_string(last_phase)+"    ";
        propmtstr+="下一个相位:"+std::to_string(next_phase)+"    ";
        propmtstr+="剩余时间:"+std::to_string(current_remain_time)+"    ";
        propmtstr+="空间占有率:{";
        for (auto k:occupancy){
            propmtstr+=std::to_string(k)+";";
        }
        propmtstr+="}\t";
        propmtstr+="推理结果:"+std::to_string(llmres);
        std::cout << propmtstr << std::endl;
        logger.log(Logger::INFO,propmtstr);*/
      auto run_end=std::chrono::high_resolution_clock::now();
      auto run_dur=std::chrono::duration_cast<std::chrono::milliseconds>(
                run_end - run_start
        ).count();
      //std::cout << "单次循环时间"  <<  run_dur<<std:: endl;
      std::this_thread::sleep_for(std::chrono::milliseconds (2500));

        //    =====循环结束=====
    }
    //退出手动控制
    receiver.join();

    //client1.exitControl();
    client1.stop();
    //greenloss_t.join();
    query_lights.join();
    send_heart.join();
}
int main(){
    //单步测试自己的时间
    /*UdpClient client1("11.84.228.66",35102);
    std::thread t(&UdpClient::queryLight, &client1);
    t.join();

    std::thread t2(&UdpClient::heartbeat, &client1);
    t2.join();
    std::this_thread::sleep_for(std::chrono::seconds(5));
    std::cout << "开始进入手动控制" << std::endl;
    client1.enterControl();*/





    //
//    UdpClient client1("11.84.228.66",35102);
//    client1.queryStep();
//    int aaa=client1.calculateTimeLength(10);
//    std::cout << " 该灯总时间:" << aaa<<std::endl;
//    std::this_thread::sleep_for(std::chrono::seconds(5));
//    std::thread t(&UdpClient::queryLight, &client1);
//    t.join();




    //单测雷视频
//    std::thread receiver(receiveThread);
//    receiver.join();
//    while(true){
//        calculateAvgOccupancy({{2},{0,2},{1,3}},{{{17,18}}, {{1,2},{17,18}}, {{9,10},{25}}});
//    }
////  单测信号机单步控制

    /*UdpClient client2("11.84.227.130",35102);
    std::thread t(&UdpClient::queryLight, &client2);
    t.join();
    std::cout << "2秒后开始运行手控" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));
    client2.controlSignal();*/



//  单测方案接口or
//  单方案参数设置
//    while(running){
//        UdpClient client3("11.84.225.178",35102);
//        std::cout << "获取配时方案" << std::endl;
//        std::this_thread::sleep_for(std::chrono::seconds(1));
//        int number = client3.get_current_scheme();
//        std::cout << "配时方案编号为:" << number << std::endl;
//////        设置方案参数 获取状态正确
//        client3.set_scheme_paras();
//    }


//    运行程序
    char key;
    std::thread  lm(llmthread);
    //std::thread  lm(receiveThread);
    
    std::cout << "按 'q' 来执行 myFunction, 或按其他键退出." << std::endl;


    while (true) {
        key = getch();

        if (key == 'q') {
            std::cout << "准备结束"  << std:: endl;
            running= false;
            lm.join();
            std::this_thread::sleep_for(std::chrono::seconds(4));
           break;
//            client1.exitControl();
//            client1.stop();

        } else {
        sleep(1000);
            //break; // 按下非 'q' 键则退出循环
        }
    }
    std::cout << "程序结束." << std::endl;


}