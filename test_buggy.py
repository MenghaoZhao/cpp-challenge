#!/usr/bin/env python3
import subprocess
import sys

def test_buggy():
    # 启动buggy程序
    proc = subprocess.Popen(
        ['.\buggy.exe'],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True
    )
    
    # 输入测试数据
    input_data = '''apple
banana
apple
cherry
banana
apple
end
apple
cherry
orange
''' 
    
    # 与程序交互
    stdout, stderr = proc.communicate(input=input_data)
    
    # 检查返回码
    if proc.returncode != 0:
        print(f"程序运行失败，返回码: {proc.returncode}")
        print(f"错误输出: {stderr}")
        return False
    
    # 检查输出
    print("程序输出:")
    print(stdout)
    
    # 验证结果
    expected_lines = [
        "=== Word list:",
        "apple 3",
        "banana 2", 
        "cherry 1",
        "SUCCESS: 'apple' was present 3 times in the initial word list",
        "SUCCESS: 'cherry' was present 1 times in the initial word list",
        "'orange' was NOT found in the initial word list",
        "=== Total words found: 2"
    ]
    
    all_found = True
    for expected in expected_lines:
        if expected not in stdout:
            print(f"ERROR: 未找到预期输出: '{expected}'")
            all_found = False
    
    if all_found:
        print("\n所有测试通过!")
        return True
    else:
        print("\n测试失败!")
        return False

if __name__ == "__main__":
    success = test_buggy()
    sys.exit(0 if success else 1)