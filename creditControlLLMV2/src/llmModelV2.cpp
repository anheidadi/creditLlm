//
// Created by 87293 on 2025/7/1.
//
#include "includeHeader.h"
#include "llmModelV2.h"
// 定义输入数据结构
struct InputDataV2 {
    std::vector<int> phase_order_numbers;
    int current_phase_num;
    int current_phase_time_number;
    int last_phase_num;
    int next_phase_num;
    std::vector<float> occupancy_data;
};
LlmModelV2::~LlmModelV2(){
    int ret =rkllm_destroy(llmHandleV2);
    if(ret==0){
        std::cout << "success destory"  << std:: endl;
    } else{
        std::cout << "释放模型失败"  << std:: endl;
    }

}
int LlmModelV2::callbackV2(RKLLMResult *result, void *userdata, LLMCallState state)
{
    if (state == RKLLM_RUN_FINISH)
    {
        printf("\n");
    } else if (state == RKLLM_RUN_ERROR) {
        printf("\\run error\n");
    } else if (state == RKLLM_RUN_NORMAL) {
        /* ================================================================================================================
        若使用GET_LAST_HIDDEN_LAYER功能,callback接口会回传内存指针:last_hidden_layer,token数量:num_tokens与隐藏层大小:embd_size
        通过这三个参数可以取得last_hidden_layer中的数据
        注:需要在当前callback中获取,若未及时获取,下一次callback会将该指针释放
        ===============================================================================================================*/
        /* if (result->last_hidden_layer.embd_size != 0 && result->last_hidden_layer.num_tokens != 0) {
             int data_size = result->last_hidden_layer.embd_size * result->last_hidden_layer.num_tokens * sizeof(float);
             printf("\ndata_size:%d",data_size);
             std::ofstream outFile("last_hidden_layer.bin", std::ios::binary);
             if (outFile.is_open()) {
                 outFile.write(reinterpret_cast<const char*>(result->last_hidden_layer.hidden_states), data_size);
                 outFile.close();
                 std::cout << "Data saved to output.bin successfully!" << std::endl;
             } else {
                 std::cerr << "Failed to open the file for writing!" << std::endl;
             }
         }*/

        std::string str(result->text);
        result_textV2=result_textV2+str;

    }
    return 0;
}
LlmModelV2::LlmModelV2() {

    param2.top_k = 20;
    param2.top_p = 0.8;
    param2.temperature = 0.7;
    param2.repeat_penalty = 1.1;
    param2.frequency_penalty = 0.0;
    param2.presence_penalty = 0.0;
    param2.model_path=modelPath.c_str();
    std::cout<<modelPath<<endl;
    param2.max_new_tokens=9;
    param2.max_context_len=1000;
    param2.skip_special_token = true;
    param2.extend_param.base_domain_id = 0;
    param2.extend_param.embed_flash = 1;

    param2.extend_param.enabled_cpus_num=4;
    param2.extend_param.enabled_cpus_mask=CPU0|CPU1|CPU2|CPU3;
    param2.extend_param.n_batch=1;




    int ret = rkllm_init(&llmHandleV2, &param2, callbackV2);
    if(ret!=0){
        std::cout<<"加载失败"<<ret<<std::endl;

    }
    std::cout<<"加载success"<<ret<<std::endl;
    memset(&rkllm_infer_paramsV2, 0, sizeof(RKLLMInferParam));

    rkllm_infer_paramsV2.mode = RKLLM_INFER_GENERATE;

    // By default, the chat operates in single-turn mode (no context retention)
    // 0 means no history is retained, each query is independent
    rkllm_infer_paramsV2.keep_history = 0;
    rkllm_input.input_type = RKLLM_INPUT_PROMPT;



    //qwen3 use below;qwen2 mute below
    rkllm_input.enable_thinking = false;
    const char* system_prompt = "你是一个在交通繁忙路口的交通信号控制智能体，根据以下信息和规则作出决策。不要输出任何中间思考过程、工具调用或解释性文字，也不要使用 <think>、</think>。";
    const char* prefix = "<|im_start|>user\n";
    const char* postfix = "<|im_end|>\n<|im_start|>assistant\n";
    rkllm_set_chat_template(llmHandleV2, system_prompt, prefix, postfix);
}
void LlmModelV2::clearKvCache() {
    int keep_system_promprt = 1;
    int start_pos = 0;
    int end_pos = -1;
    int ret=rkllm_clear_kv_cache(llmHandleV2, keep_system_promprt, nullptr, nullptr);
    if(ret==0){
        std::cout << "clear kvcache success"  << std:: endl;
    } else{
        std::cout << "clear kvcache failed"  << std:: endl;
    }

}
void LlmModelV2::run(const string input_prompt) {
    rkllm_input.prompt_input = (char *)input_prompt.c_str();
    auto start = std::chrono::high_resolution_clock::now();
    int ret=rkllm_run(llmHandleV2, &rkllm_input, &rkllm_infer_paramsV2, NULL);
    if(ret!=0){
        std::cout << "推理出现错误问题"  << std:: endl;
    }else{
        std::cout << "推理完成"  << std:: endl;
    }
    //std::cout << "传入的输入:"  << rkllm_input.prompt_input <<std:: endl;
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - start);
    std::cout << "执行时间: " << duration.count() << " 秒" << std::endl;
    clearKvCache();
}

int extractDecisionV2(const std::string& text) {
    // 支持多种格式的正则表达式
    std::vector<std::regex> patterns = {
            std::regex(R"(decision\s*:\s*["']?(\d)["']?)", std::regex_constants::icase),
            std::regex(R"(decision["']?\s*[:：]\s*["']?(\d)["']?)", std::regex_constants::icase),
            std::regex(R"("decision"\s*:\s*["']?(\d)["']?)", std::regex_constants::icase),
            // 匹配 "决策: '1'" 或 "决策: \"1\"" 等
            std::regex(R"(决策\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            // 匹配 "决策值：1" 或 "决策值: 1"
            std::regex(R"(决策值\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            // 兼容英文 "decision"（保留原有功能）
            std::regex(R"(decision\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            // 更宽松的匹配：支持带引号的键，如 "decision": "1" 或 "决策": "1"
            std::regex(R"(["']?决策["']?\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            std::regex(R"(["']?decision["']?\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            // 匹配类似：决策值：1（无引号，中文冒号）
            std::regex(R"(决策值\s*[:：]\s*([01]))", std::regex_constants::icase),
            std::regex(R"(决策\s*[:：]\s*([01]))", std::regex_constants::icase),
            std::regex(R"(决策\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            std::regex(R"(决策\s*[:：]\s*['\"]?\s*([01])\s*['\"]?)", std::regex_constants::icase),
            std::regex(R"(决策[:：]\s([01]))", std::regex_constants::icase),  // 决策: 0

            std::regex(R"(decisions\s*:\s*["']?(\d)["']?)", std::regex_constants::icase),
            std::regex(R"(decisions["']?\s*[:：]\s*["']?(\d)["']?)", std::regex_constants::icase),
            std::regex(R"("decisions"\s*:\s*["']?(\d)["']?)", std::regex_constants::icase),
            // 匹配 "决策: '1'" 或 "决策: \"1\"" 等
            std::regex(R"(决策\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            // 匹配 "决策值：1" 或 "决策值: 1"
            std::regex(R"(决策值\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            // 兼容英文 "decision"（保留原有功能）
            std::regex(R"(decisions\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            // 更宽松的匹配：支持带引号的键，如 "decision": "1" 或 "决策": "1"
            std::regex(R"(["']?决策["']?\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            std::regex(R"(["']?decisions["']?\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            // 匹配类似：决策值：1（无引号，中文冒号）
            std::regex(R"(决策值\s*[:：]\s*([01]))", std::regex_constants::icase),
            std::regex(R"(决策\s*[:：]\s*([01]))", std::regex_constants::icase),
            std::regex(R"(决策\s*[:：]\s*["']?([01])["']?)", std::regex_constants::icase),
            std::regex(R"(决策\s*[:：]\s*['\"]?\s*([01])\s*['\"]?)", std::regex_constants::icase),
            std::regex(R"(决策[:：]\s([01]))", std::regex_constants::icase)  // 决策: 0
    };

    for (const auto& pattern : patterns) {
        std::smatch matches;
        if (std::regex_search(text, matches, pattern)) {
            std::string decision_str = matches[1].str();
            if (decision_str == "0" || decision_str == "1") {
                int decision = std::stoi(decision_str);
                return decision;
            }
        }
    }

    std::cout << "未找到有效的decision值" << std::endl;
    return 1;
}

std::string vectorToPhaseStringV2(const std::vector<int>& phase_numbers) {
    if (phase_numbers.empty()) {
        return "[]";
    }

    std::string result = "[";

    for (size_t i = 0; i < phase_numbers.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += "'相位" + std::to_string(phase_numbers[i]) + "'";
    }

    result += "]";
    return result;
}

std::string formatPhaseOccupancyV2(const std::vector<float>& occupancy_data) {
    std::stringstream ss;
    ss << "{";
    int nfact = 1;
    for (size_t i = 0; i < occupancy_data.size(); ++i) {
        if (occupancy_data[i]>18) nfact =1;
    }


    for (size_t i = 0; i < occupancy_data.size(); ++i) {
        if (i > 0) ss << ", ";
        ss << "'相位" << i << "': '" << std::fixed << std::setprecision(2)
           << occupancy_data[i]/nfact << "%'";
    }

    ss << "}";
    return ss.str();
}

int LlmModelV2::llm_decision(int current_phase_num, int current_phase_time_number, const std::vector<int>&phase_order_numbers, int last_phase_num, int next_phase_num, const std::vector<float>& occupancy_datas){
    std::stringstream ss;
    std::string current_phase = "相位" + std::to_string(current_phase_num);
    std::string current_phase_time = std::to_string(current_phase_time_number);
    std::string phase_order = vectorToPhaseStringV2(phase_order_numbers);
    std::string last_phase = "相位" + std::to_string(last_phase_num);
    std::string next_phase = "相位" + std::to_string(next_phase_num);
    std::string phase_occupancy = formatPhaseOccupancyV2(occupancy_datas);
    std::string system = "你是一个在交通繁忙路口的交通信号控制智能体，请根据以下规则作出决策：";
    std::string advices = "\n你只能从['0','1']中选择其中一项动作来控制交通灯，缓解拥堵。 \"0\":切换到下一相位，下一个相位开启绿灯。 \"1\":保持当前相位，当前相位保持绿灯。";
    std::string suggestions = "建议："
                              "\n- 在做决定时优先考虑当前相位的拥堵水平。"
                              "\n- 确保在做出决定之前考虑所有提供的信息。"
                              "\n- 当前相位最大持续时间限制值为45秒。"
                              "\n- 考虑相位顺序，以避免造成额外的堵塞。"
                              "\n- 如果当前相位已达到其最大持续时间，则切换到下一相位。"
                              "\n- 如果当前相位持续时间小于15秒，则保持当前相位。"
                              "\n- 如果当前相位的拥堵水平大于0，且持续时间显著小于最大持续时间，则保持当前相位。"
                              "\n- 如果当前相位的拥堵水平与其他相位的拥堵水平差距不大，但持续时间较长时，则切换前相位"
                              "\n- 如果其他相位的拥堵水平较高，则尽快切到下一相位。";

    ss << system << " "
       << "\n- 当前的相位是" << current_phase << "。"
       << "\n- 当前相位已经持续了" << current_phase_time << "秒。 "
       << "\n- 相位顺序是" << phase_order << "。"
       << "\n- 上一个相位是" << last_phase << "。"
       << "\n- 下一个相位是" << next_phase << "。"
       << "\n- 每个相位的拥堵水平是" << phase_occupancy << "。"
       << " " << advices << " "
       << "\n分析交通状况，思考你的动作选择，做出合理的决定。当你做出最终决定后，按照格式输出:\n'decision': '值'。\n"
          "'explanation':动作解释。\n"
       << suggestions;
    std::string input_str = ss.str();
    //std::cout<< "模型的输入--" << endl<<input_str << endl<<"输入结束" << std::endl;
//    input_str = "中国的首都是哪里，请只回答出地名。朝鲜的首都是哪里，请只回答出地名。日本的首都是哪里，请只回答出地名。越南的首都是哪里，请只回答出地名。越南的首都是哪里，请只回答出地名。越南的首都是哪里，请只回答出地名。越南的首都是哪里，请只回答出地名。";
    run(input_str);
    // 获取结果并提取decision
    std::string output = LlmModelV2::result_textV2;
    std::cout <<"模型的输出" <<output << "输出结束" <<std::endl;

    int decision;
    int num = std::stoi(current_phase_time);
    int decision1 = extractDecisionV2(output);
    if (occupancy_datas.size()>=3)
    {
        if (occupancy_datas[2] / (occupancy_datas[1]+0.5) > 2 && current_phase_time_number <30 && current_phase_num == 2)
            decision = 1;
        else if (occupancy_datas[2]>10 && current_phase_time_number <30 && current_phase_num == 2)
            decision = 1;

        else
        {
            decision = decision1;
        }
    }
    else
    {
        decision = decision1;
    }
    std::cout <<"Control decision:" <<decision<<"-fixe-"<<decision1<<std::endl;
    result_textV2="";
    return decision;
}
std::string LlmModelV2::result_textV2="";
// 解析 occupancy 字符串为 vector<float>
std::vector<float> parseOccupancyV2(const std::string& occupancy_str) {
    std::vector<float> result;
    // 去掉大括号
    std::string clean_str = occupancy_str;
    if (!clean_str.empty() && clean_str.front() == '{') {
        clean_str = clean_str.substr(1);
    }
    if (!clean_str.empty() && clean_str.back() == '}') {
        clean_str = clean_str.substr(0, clean_str.length() - 1);
    }

    std::stringstream ss(clean_str);
    std::string item;

    while (std::getline(ss, item, ',')) {
        // 去掉空格
        item.erase(0, item.find_first_not_of(" \t"));
        item.erase(item.find_last_not_of(" \t") + 1);
        if (!item.empty()) {
            result.push_back(std::stof(item));
        }
    }

    return result;
}

// 解析 phase_order 字符串为 vector<int>
std::vector<int> parsePhaseOrderV2(const std::string& phase_order_str) {
    std::vector<int> result;
    std::string clean_str = phase_order_str;

    if (!clean_str.empty() && clean_str.front() == '{') {
        clean_str = clean_str.substr(1);
    }
    if (!clean_str.empty() && clean_str.back() == '}') {
        clean_str = clean_str.substr(0, clean_str.length() - 1);
    }

    std::stringstream ss(clean_str);
    std::string item;

    while (std::getline(ss, item, ',')) {
        item.erase(0, item.find_first_not_of(" \t"));
        item.erase(item.find_last_not_of(" \t") + 1);
        if (!item.empty()) {
            result.push_back(std::stoi(item));
        }
    }

    return result;
}

// 从CSV文件读取数据
std::vector<InputDataV2> readInputDataV2FromFileV2(const std::string& filename) {
    std::vector<InputDataV2> inputs;
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "无法打开文件: " << filename << std::endl;
        return inputs;
    }

    std::string line;
    while (std::getline(file, line)) {
        // 移除行尾的 \r 字符
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) continue;

        std::vector<std::string> tokens;
        std::stringstream lineStream(line);
        std::string cell;

        // 解析CSV行
        while (std::getline(lineStream, cell, ',')) {
            // 移除引号
            if (!cell.empty() && cell.front() == '\"') {
                cell = cell.substr(1);
            }
            if (!cell.empty() && cell.back() == '\"') {
                cell = cell.substr(0, cell.length() - 1);
            }
            tokens.push_back(cell);
        }

        // 检查字段数量
        if (tokens.size() >= 7) {
            try {
                InputDataV2 data;
                data.current_phase_num = std::stoi(tokens[0]);
                data.current_phase_time_number = std::stoi(tokens[1]);
                data.last_phase_num = std::stoi(tokens[2]);
                data.next_phase_num = std::stoi(tokens[3]);
                std::string phase_order_str = tokens[4] + "," + tokens[5] + "," + tokens[6];
                data.phase_order_numbers = parsePhaseOrderV2(phase_order_str);
                std::string occupancy_str = tokens[7] + "," + tokens[8] + "," + tokens[9];
                data.occupancy_data = parseOccupancyV2(occupancy_str);

                inputs.push_back(data);
            } catch (const std::exception& e) {
                std::cerr << "解析错误，行: " << line << " 错误: " << e.what() << std::endl;
            }
        }
    }

    file.close();
    std::cout << "成功读取 " << inputs.size() << " 条数据" << std::endl;
    return inputs;
}

//int main(){
//    auto total_start = std::chrono::high_resolution_clock::now();
//    try {
//        LlmModelV2 model = LlmModelV2();
//        std::vector<int> results;
//
//        // 从文件读取数据
//        std::vector<InputDataV2> inputs = readInputDataV2FromFileV2("../src/input_data.csv");
//
//        if (inputs.empty()) {
//            std::cerr << "没有读取到有效数据" << std::endl;
//            return 1;
//        }
//
//        std::cout << "开始处理 " << inputs.size() << " 条数据..." << std::endl;
//
//        for (size_t i = 0; i < inputs.size(); ++i) {
//            std::cout << "处理第 " << (i+1) << " 条数据..." << std::endl;
//
//            const auto& input = inputs[i];
//            int d = model.llm_decision(
//                input.current_phase_num,
//                input.current_phase_time_number,
//                input.phase_order_numbers,
//                input.last_phase_num,
//                input.next_phase_num,
//                input.occupancy_data
//            );
//
//            results.push_back(d);
//            std::cout << "decision: " << d << std::endl;
//
//            // 可选：添加小延迟避免模型过载
//            // std::this_thread::sleep_for(std::chrono::milliseconds(50));
//        }
//
//        // 输出所有结果
//        std::cout << "\n所有决策结果: ";
//        for (int r : results) {
//            std::cout << r << " ";
//        }
//        std::cout << std::endl;
//
//    } catch (const std::exception& e) {
//        std::cerr << "程序异常: " << e.what() << std::endl;
//        return 1;
//    }
//
//    auto total_end = std::chrono::high_resolution_clock::now();
//    auto total_duration = std::chrono::duration_cast<std::chrono::seconds>(total_end - total_start);
//    std::cout << "总执行时间: " << total_duration.count() << " 秒" << std::endl;
//}