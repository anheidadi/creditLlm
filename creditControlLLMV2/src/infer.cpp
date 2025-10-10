//
// Created by 87293 on 2025/7/1.
//

#include "llmModel.h"


int main(){

    LlmModel model;
//    model.run("介绍下北京");
    std::cout << "另外一个答案"  << std:: endl;
    string s="As an AI controlling the traffic signal light at a busy intersection, \n"
             "make a decision based on the following information and rules: \n"
             "- The current phase is {current_phase}\n"
             "- The current phase has lasted for {current_phase_time} seconds\n"
             "- The phase order is {phase_order}\n"
             "- The previous phase was {last_phase}\n"
             "- The next phase is {next_phase}\n"
             "- Congestion levels for each traffic movement: {phase_occupancy}\n"
             "\n"
             "You can only choose one of the following actions to control traffic lights to alleviate congestion: ['0','1'].\n"
             "\"0\": Switch to the next phase.\"1\": Maintain the current phase. \n"
             "Analyze the situation, consider your options, and make a reasoned decision. Once you have made your final decision, \n"
             "output it in the following format:\n"
             "{format_instructions}\n"
             "\n"
             "Suggestions:\n"
             "- Prioritize the current level of congestion when making your decision.\n"
             "- Ensure to take into account all the provided information before making a decision.\n"
             "- The maximum duration of the current phase is 130 seconds.\n"
             "- Consider the phase order to avoid creating additional congestion.\n"
             "- If the current phase has reached its maximum duration or if congestion levels are low, \n"
             "it might be wise to switch to the next phase.\n"
             "- If the current phase is still within the acceptable duration and congestion levels are higher than 25%, \n"
             "maintaining the current phase could be beneficial.";

    model.run(s);







}
