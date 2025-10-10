//
// Created by 87293 on 2025/9/25.
//

#ifndef CREDITCONTROLLLM_LLMMODELV2_H
#define CREDITCONTROLLLM_LLMMODELV2_H
#include "includeHeader.h"

using namespace std;
class LlmModelV2{
public:
    static  int callbackV2(RKLLMResult *result, void *userdata, LLMCallState state);
    explicit LlmModelV2();
    void clearKvCache();
    void run(const string input_prompt);
    int llm_decision(int current_phase_num, int current_phase_time_number, const std::vector<int>&phase_order_numbers, int last_phase_num, int next_phase_num, const std::vector<float>& occupancy_datas);
    ~LlmModelV2();

public:
    RKLLMParam param2=rkllm_createDefaultParam();
    //const string modelPath="../Qwen2_5-1_5B.rkllm";
    const string modelPath="../Qwen3_1_7B.rkllm";
    LLMHandle llmHandleV2 = nullptr;
    RKLLMInferParam rkllm_infer_paramsV2;
    RKLLMInput rkllm_input;
    static string result_textV2;



};

#endif //CREDITCONTROLLLM_LLMMODELV2_H
