//
// Created by 87293 on 2025/7/1.
//

#ifndef CREDITCONTROLLLM_LLMMODEL_H
#define CREDITCONTROLLLM_LLMMODEL_H
#include "includeHeader.h"
using namespace std;

class LlmModel{
public:
    static  int callback(RKLLMResult *result, void *userdata, LLMCallState state);
    explicit LlmModel();
    void clearKvCache();
    void run(const string input_prompt);
    int llm_decision(int current_phase_num, int current_phase_time_number, const std::vector<int>&phase_order_numbers, int last_phase_num, int next_phase_num, const std::vector<float>& occupancy_datas);
    ~LlmModel();

public:
    RKLLMParam param=rkllm_createDefaultParam();
    //const string modelPath="../Qwen2_5-1_5B.rkllm";
    const string modelPath="../Qwen3_1_7B.rkllm";
    LLMHandle llmHandle = nullptr;
    RKLLMInferParam rkllm_infer_params;
    RKLLMInput rkllm_input;
    static string result_text;




};

#endif //CREDITCONTROLLLM_LLMMODEL_H
