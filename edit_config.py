#!/usr/bin/env python3
"""
ArbiZero JSON Configuration Editor
快速编辑和验证配置参数的Python脚本
"""

import json
import sys
import os
from typing import Dict, Any

CONFIG_FILE = "config.json"

def load_config() -> Dict[Any, Any]:
    """加载配置文件"""
    if not os.path.exists(CONFIG_FILE):
        print(f"错误: 配置文件 {CONFIG_FILE} 不存在!")
        sys.exit(1)
    
    with open(CONFIG_FILE, 'r', encoding='utf-8') as f:
        return json.load(f)

def save_config(config: Dict[Any, Any]):
    """保存配置文件"""
    # 创建备份
    backup_file = f"{CONFIG_FILE}.backup"
    if os.path.exists(CONFIG_FILE):
        os.rename(CONFIG_FILE, backup_file)
        print(f"已创建备份: {backup_file}")
    
    with open(CONFIG_FILE, 'w', encoding='utf-8') as f:
        json.dump(config, f, indent=2, ensure_ascii=False)
    print("配置已保存!")

def show_current_config(config: Dict[Any, Any]):
    """显示当前配置概要"""
    print("\n=== 当前配置概要 ===")
    
    # 策略配置
    strategy = config.get('strategy', {})
    print(f"最小利润阈值: {strategy.get('min_profit_threshold', 0)*100:.2f}%")
    print(f"最大仓位: {strategy.get('max_position_size', 0)} USDT")
    print(f"检查间隔: {strategy.get('check_interval', 0)} 秒")
    print(f"交易模式: {strategy.get('trading_mode', 'unknown')}")
    print(f"交易启用: {'是' if strategy.get('trading_enabled', False) else '否'}")
    
    # 交易对配置
    pairs = config.get('arbitrage_pairs', [])
    enabled_pairs = [p for p in pairs if p.get('enabled', False)]
    print(f"\n交易对: {len(pairs)} 个配置, {len(enabled_pairs)} 个启用")
    
    for pair in pairs:
        status = "✅" if pair.get('enabled', False) else "❌"
        print(f"  {status} {pair.get('name', 'Unknown')}: "
              f"{pair.get('price_diff_threshold', 0)*100:.2f}% 阈值, "
              f"{pair.get('trade_amount', 0)} USDT")
    
    # 风险管理
    risk = config.get('risk_management', {})
    print(f"\n风险管理:")
    print(f"  最大日交易次数: {risk.get('max_daily_trades', 0)}")
    print(f"  最大日损失: {risk.get('max_daily_loss', 0)} USDT")
    print(f"  紧急止损: {risk.get('emergency_stop_loss', 0)*100:.1f}%")

def quick_edit_menu(config: Dict[Any, Any]):
    """快速编辑菜单"""
    while True:
        print("\n=== 快速编辑菜单 ===")
        print("1. 启用/禁用交易")
        print("2. 切换交易模式 (test/live)")
        print("3. 修改利润阈值")
        print("4. 修改最大仓位")
        print("5. 启用/禁用交易对")
        print("6. 修改交易对参数")
        print("7. 风险管理设置")
        print("8. 显示当前配置")
        print("9. 保存并退出")
        print("0. 不保存退出")
        
        choice = input("\n选择操作 (0-9): ").strip()
        
        if choice == '1':
            current = config['strategy']['trading_enabled']
            print(f"当前交易状态: {'启用' if current else '禁用'}")
            new_status = input("启用交易? (y/n): ").strip().lower()
            config['strategy']['trading_enabled'] = new_status in ['y', 'yes', '是']
            print(f"交易状态已更新为: {'启用' if config['strategy']['trading_enabled'] else '禁用'}")
        
        elif choice == '2':
            current = config['strategy']['trading_mode']
            print(f"当前交易模式: {current}")
            print("1. test (测试模式)")
            print("2. live (实盘模式)")
            mode_choice = input("选择模式 (1/2): ").strip()
            if mode_choice == '1':
                config['strategy']['trading_mode'] = 'test'
                print("已切换到测试模式")
            elif mode_choice == '2':
                config['strategy']['trading_mode'] = 'live'
                print("⚠️  已切换到实盘模式!")
        
        elif choice == '3':
            current = config['strategy']['min_profit_threshold']
            print(f"当前利润阈值: {current*100:.3f}%")
            try:
                new_threshold = float(input("新的利润阈值 (例如: 0.001 表示 0.1%): "))
                config['strategy']['min_profit_threshold'] = new_threshold
                print(f"利润阈值已更新为: {new_threshold*100:.3f}%")
            except ValueError:
                print("输入无效!")
        
        elif choice == '4':
            current = config['strategy']['max_position_size']
            print(f"当前最大仓位: {current} USDT")
            try:
                new_size = float(input("新的最大仓位 (USDT): "))
                config['strategy']['max_position_size'] = new_size
                print(f"最大仓位已更新为: {new_size} USDT")
            except ValueError:
                print("输入无效!")
        
        elif choice == '5':
            print("\n可用交易对:")
            for i, pair in enumerate(config['arbitrage_pairs']):
                status = "启用" if pair['enabled'] else "禁用"
                print(f"{i+1}. {pair['name']} ({status})")
            
            try:
                pair_idx = int(input("选择交易对编号: ")) - 1
                if 0 <= pair_idx < len(config['arbitrage_pairs']):
                    pair = config['arbitrage_pairs'][pair_idx]
                    current_status = pair['enabled']
                    enable = input(f"启用 {pair['name']}? (y/n): ").strip().lower()
                    pair['enabled'] = enable in ['y', 'yes', '是']
                    print(f"{pair['name']} 已{'启用' if pair['enabled'] else '禁用'}")
                else:
                    print("无效的编号!")
            except ValueError:
                print("输入无效!")
        
        elif choice == '6':
            print("\n可用交易对:")
            for i, pair in enumerate(config['arbitrage_pairs']):
                print(f"{i+1}. {pair['name']}")
            
            try:
                pair_idx = int(input("选择要修改的交易对编号: ")) - 1
                if 0 <= pair_idx < len(config['arbitrage_pairs']):
                    pair = config['arbitrage_pairs'][pair_idx]
                    print(f"\n修改 {pair['name']} 的参数:")
                    print(f"1. 价格差异阈值 (当前: {pair['price_diff_threshold']*100:.2f}%)")
                    print(f"2. 交易金额 (当前: {pair['trade_amount']} USDT)")
                    
                    param_choice = input("选择要修改的参数 (1/2): ").strip()
                    
                    if param_choice == '1':
                        new_threshold = float(input("新的价格差异阈值 (例如: 0.002 表示 0.2%): "))
                        pair['price_diff_threshold'] = new_threshold
                        print(f"阈值已更新为: {new_threshold*100:.2f}%")
                    elif param_choice == '2':
                        new_amount = float(input("新的交易金额 (USDT): "))
                        pair['trade_amount'] = new_amount
                        print(f"交易金额已更新为: {new_amount} USDT")
                else:
                    print("无效的编号!")
            except ValueError:
                print("输入无效!")
        
        elif choice == '7':
            risk = config['risk_management']
            print(f"\n当前风险管理设置:")
            print(f"1. 最大日交易次数: {risk['max_daily_trades']}")
            print(f"2. 最大日损失: {risk['max_daily_loss']} USDT")
            print(f"3. 紧急止损: {risk['emergency_stop_loss']*100:.1f}%")
            
            risk_choice = input("选择要修改的设置 (1/2/3): ").strip()
            try:
                if risk_choice == '1':
                    new_trades = int(input("新的最大日交易次数: "))
                    risk['max_daily_trades'] = new_trades
                    print(f"最大日交易次数已更新为: {new_trades}")
                elif risk_choice == '2':
                    new_loss = float(input("新的最大日损失 (USDT): "))
                    risk['max_daily_loss'] = new_loss
                    print(f"最大日损失已更新为: {new_loss} USDT")
                elif risk_choice == '3':
                    new_stop = float(input("新的紧急止损比例 (例如: 0.05 表示 5%): "))
                    risk['emergency_stop_loss'] = new_stop
                    print(f"紧急止损已更新为: {new_stop*100:.1f}%")
            except ValueError:
                print("输入无效!")
        
        elif choice == '8':
            show_current_config(config)
        
        elif choice == '9':
            save_config(config)
            break
        
        elif choice == '0':
            print("退出但不保存更改")
            break
        
        else:
            print("无效选择!")

def main():
    """主函数"""
    print("=== ArbiZero JSON配置编辑器 ===")
    
    if len(sys.argv) > 1:
        command = sys.argv[1]
        config = load_config()
        
        if command == "show":
            show_current_config(config)
        elif command == "enable-trading":
            config['strategy']['trading_enabled'] = True
            save_config(config)
            print("交易已启用")
        elif command == "disable-trading":
            config['strategy']['trading_enabled'] = False
            save_config(config)
            print("交易已禁用")
        elif command == "test-mode":
            config['strategy']['trading_mode'] = 'test'
            save_config(config)
            print("已切换到测试模式")
        elif command == "live-mode":
            config['strategy']['trading_mode'] = 'live'
            save_config(config)
            print("⚠️  已切换到实盘模式!")
        else:
            print(f"未知命令: {command}")
            print("可用命令: show, enable-trading, disable-trading, test-mode, live-mode")
    else:
        # 交互模式
        config = load_config()
        show_current_config(config)
        quick_edit_menu(config)

if __name__ == "__main__":
    main()
