"""加载模型、加载分词器、模型推理"""
from modelscope import AutoModelForCausalLM, AutoTokenizer
from llm_prompt import SYSTEM_PROMPT
class llm():
    def __init__(self):
        #model_name = "Qwen/Qwen3-32B"  E:\joytemp\LLM-Assisted-Light\HisModels\Qwen3-1.7B
        # model_name = "Qwen3-1.7B"
        model_name = "E:\joytemp\LLM-Assisted-Light\HisModels\Qwen3-1.7B"
        self.tokenizer = AutoTokenizer.from_pretrained(model_name)
        self.model = AutoModelForCausalLM.from_pretrained(
        model_name,
        torch_dtype="auto",
        device_map="auto"
    )

    def model_input(self,content_message):
        messages = [
                {"role": "system", "content": SYSTEM_PROMPT},
                {"role": "user", "content": content_message}
            ]
        text = self.tokenizer.apply_chat_template(
            messages,
            tokenize=False,
            add_generation_prompt=True,
            enable_thinking=False # Switches between thinking and non-thinking modes. Default is True. False
        )
        self.model_inputs = self.tokenizer([text], return_tensors="pt").to(self.model.device)

    def model_generate(self):
        generated_ids = self.model.generate(
            **self.model_inputs,
            max_new_tokens=100
        )
        output_ids = generated_ids[0][len(self.model_inputs.input_ids[0]):].tolist() 

        # parsing thinking content
        try:
            # rindex finding 151668 (</think>)
            index = len(output_ids) - output_ids[::-1].index(151668)
        except ValueError:
            index = 0

        thinking_content = self.tokenizer.decode(output_ids[:index], skip_special_tokens=True).strip("\n")
        content = self.tokenizer.decode(output_ids[index:], skip_special_tokens=True).strip("\n")

        return thinking_content, content