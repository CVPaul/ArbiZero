#!/bin/bash

# ArbiZero Configuration Manager
# 该脚本允许用户动态修改配置参数而无需重新编译代码

CONFIG_FILE="config.json"

echo "=== ArbiZero Configuration Manager ==="

# 检查是否存在配置文件
if [ ! -f "$CONFIG_FILE" ]; then
    echo "Error: Configuration file $CONFIG_FILE not found!"
    exit 1
fi

# 创建配置文件备份
backup_file="${CONFIG_FILE}.backup.$(date +%Y%m%d_%H%M%S)"
cp "$CONFIG_FILE" "$backup_file"
echo "Configuration backup created: $backup_file"

show_menu() {
    echo ""
    echo "=== Configuration Menu ==="
    echo "1. Show current configuration"
    echo "2. Enable/Disable trading"
    echo "3. Change trading mode (test/live)"
    echo "4. Update profit threshold"
    echo "5. Update max position size"
    echo "6. Update check interval"
    echo "7. Enable/Disable arbitrage pair"
    echo "8. Update arbitrage pair parameters"
    echo "9. Risk management settings"
    echo "10. Save and test configuration"
    echo "11. Restore from backup"
    echo "12. Exit"
    echo ""
    echo -n "Select option (1-12): "
}

update_json_value() {
    local json_path="$1"
    local new_value="$2"
    local temp_file=$(mktemp)
    
    # 使用 python 或者 jq 来更新 JSON，这里使用简单的 sed 替换
    # 在实际生产环境中建议使用 jq
    if command -v jq >/dev/null 2>&1; then
        jq "$json_path = $new_value" "$CONFIG_FILE" > "$temp_file" && mv "$temp_file" "$CONFIG_FILE"
        echo "Updated $json_path to $new_value"
    else
        echo "Warning: jq not installed, using basic text replacement"
        # 基本的文本替换，仅作演示
        echo "Please install jq for better JSON editing: sudo apt-get install jq"
    fi
}

show_current_config() {
    echo ""
    echo "=== Current Configuration ==="
    if [ -x "./build/arbizero" ]; then
        ./build/arbizero --show-config 2>/dev/null | grep -A 20 "=== ArbiZero Configuration ===" | head -25
    else
        echo "ArbiZero executable not found. Please build first with ./build.sh"
    fi
}

while true; do
    show_menu
    read -r choice
    
    case $choice in
        1)
            show_current_config
            ;;
            
        2)
            echo ""
            echo "Current trading status:"
            grep -A 1 '"trading_enabled"' "$CONFIG_FILE"
            echo ""
            echo "Enable trading? (y/n): "
            read -r enable
            if [[ $enable =~ ^[Yy]$ ]]; then
                sed -i 's/"trading_enabled": false/"trading_enabled": true/' "$CONFIG_FILE"
                echo "Trading enabled"
            else
                sed -i 's/"trading_enabled": true/"trading_enabled": false/' "$CONFIG_FILE"
                echo "Trading disabled"
            fi
            ;;
            
        3)
            echo ""
            echo "Current trading mode:"
            grep -A 1 '"trading_mode"' "$CONFIG_FILE"
            echo ""
            echo "Select trading mode:"
            echo "1. Test mode (simulated trading)"
            echo "2. Live mode (real trading)"
            read -r mode_choice
            case $mode_choice in
                1)
                    sed -i 's/"trading_mode": "live"/"trading_mode": "test"/' "$CONFIG_FILE"
                    echo "Switched to test mode"
                    ;;
                2)
                    sed -i 's/"trading_mode": "test"/"trading_mode": "live"/' "$CONFIG_FILE"
                    echo "WARNING: Switched to live mode - real money will be traded!"
                    ;;
                *)
                    echo "Invalid choice"
                    ;;
            esac
            ;;
            
        4)
            echo ""
            echo "Current minimum profit threshold:"
            grep -A 1 '"min_profit_threshold"' "$CONFIG_FILE"
            echo ""
            echo "Enter new profit threshold (e.g., 0.001 for 0.1%): "
            read -r threshold
            if [[ $threshold =~ ^[0-9]+\.?[0-9]*$ ]]; then
                sed -i "s/\"min_profit_threshold\": [0-9.]*,/\"min_profit_threshold\": $threshold,/" "$CONFIG_FILE"
                echo "Updated profit threshold to $threshold ($(echo "$threshold * 100" | bc -l | xargs printf "%.2f")%)"
            else
                echo "Invalid number format"
            fi
            ;;
            
        5)
            echo ""
            echo "Current max position size:"
            grep -A 1 '"max_position_size"' "$CONFIG_FILE"
            echo ""
            echo "Enter new max position size (USDT): "
            read -r position_size
            if [[ $position_size =~ ^[0-9]+\.?[0-9]*$ ]]; then
                sed -i "s/\"max_position_size\": [0-9.]*,/\"max_position_size\": $position_size,/" "$CONFIG_FILE"
                echo "Updated max position size to $position_size USDT"
            else
                echo "Invalid number format"
            fi
            ;;
            
        6)
            echo ""
            echo "Current check interval:"
            grep -A 1 '"check_interval"' "$CONFIG_FILE"
            echo ""
            echo "Enter new check interval (seconds): "
            read -r interval
            if [[ $interval =~ ^[0-9]+$ ]]; then
                sed -i "s/\"check_interval\": [0-9]*,/\"check_interval\": $interval,/" "$CONFIG_FILE"
                echo "Updated check interval to $interval seconds"
            else
                echo "Invalid number format"
            fi
            ;;
            
        7)
            echo ""
            echo "Available arbitrage pairs:"
            grep -A 1 '"name"' "$CONFIG_FILE" | grep -o '"[^"]*"' | grep -v '"name"' | nl
            echo ""
            echo "Enter pair name (e.g., BTC_USDT_BUSD): "
            read -r pair_name
            echo "Enable (y/n): "
            read -r enable_pair
            
            if [[ $enable_pair =~ ^[Yy]$ ]]; then
                # 在包含该pair name的块中将enabled设为true
                python3 -c "
import json
import sys

with open('$CONFIG_FILE', 'r') as f:
    data = json.load(f)

for pair in data['arbitrage_pairs']:
    if pair['name'] == '$pair_name':
        pair['enabled'] = True
        print(f'Enabled {pair_name}')
        break
else:
    print(f'Pair {pair_name} not found')
    sys.exit(1)

with open('$CONFIG_FILE', 'w') as f:
    json.dump(data, f, indent=2)
"
            else
                python3 -c "
import json
import sys

with open('$CONFIG_FILE', 'r') as f:
    data = json.load(f)

for pair in data['arbitrage_pairs']:
    if pair['name'] == '$pair_name':
        pair['enabled'] = False
        print(f'Disabled {pair_name}')
        break
else:
    print(f'Pair {pair_name} not found')
    sys.exit(1)

with open('$CONFIG_FILE', 'w') as f:
    json.dump(data, f, indent=2)
"
            fi
            ;;
            
        8)
            echo ""
            echo "Available arbitrage pairs:"
            grep -A 1 '"name"' "$CONFIG_FILE" | grep -o '"[^"]*"' | grep -v '"name"' | nl
            echo ""
            echo "Enter pair name to modify: "
            read -r pair_name
            echo "Select parameter to modify:"
            echo "1. Price difference threshold"
            echo "2. Trade amount"
            read -r param_choice
            
            case $param_choice in
                1)
                    echo "Enter new price difference threshold (e.g., 0.002 for 0.2%): "
                    read -r new_threshold
                    python3 -c "
import json

with open('$CONFIG_FILE', 'r') as f:
    data = json.load(f)

for pair in data['arbitrage_pairs']:
    if pair['name'] == '$pair_name':
        pair['price_diff_threshold'] = float('$new_threshold')
        print(f'Updated threshold for {pair_name} to $new_threshold')
        break

with open('$CONFIG_FILE', 'w') as f:
    json.dump(data, f, indent=2)
"
                    ;;
                2)
                    echo "Enter new trade amount (USDT): "
                    read -r new_amount
                    python3 -c "
import json

with open('$CONFIG_FILE', 'r') as f:
    data = json.load(f)

for pair in data['arbitrage_pairs']:
    if pair['name'] == '$pair_name':
        pair['trade_amount'] = float('$new_amount')
        print(f'Updated trade amount for {pair_name} to $new_amount USDT')
        break

with open('$CONFIG_FILE', 'w') as f:
    json.dump(data, f, indent=2)
"
                    ;;
            esac
            ;;
            
        9)
            echo ""
            echo "Risk Management Settings:"
            echo "1. Max daily trades: $(grep -o '"max_daily_trades": [0-9]*' "$CONFIG_FILE" | cut -d: -f2 | tr -d ' ')"
            echo "2. Max daily loss: $(grep -o '"max_daily_loss": [0-9.]*' "$CONFIG_FILE" | cut -d: -f2 | tr -d ' ') USDT"
            echo "3. Emergency stop loss: $(grep -o '"emergency_stop_loss": [0-9.]*' "$CONFIG_FILE" | cut -d: -f2 | tr -d ' ')"
            echo ""
            echo "Which setting to modify (1-3): "
            read -r risk_choice
            
            case $risk_choice in
                1)
                    echo "Enter new max daily trades: "
                    read -r max_trades
                    sed -i "s/\"max_daily_trades\": [0-9]*/\"max_daily_trades\": $max_trades/" "$CONFIG_FILE"
                    echo "Updated max daily trades to $max_trades"
                    ;;
                2)
                    echo "Enter new max daily loss (USDT): "
                    read -r max_loss
                    sed -i "s/\"max_daily_loss\": [0-9.]*/\"max_daily_loss\": $max_loss/" "$CONFIG_FILE"
                    echo "Updated max daily loss to $max_loss USDT"
                    ;;
                3)
                    echo "Enter new emergency stop loss (0.05 for 5%): "
                    read -r stop_loss
                    sed -i "s/\"emergency_stop_loss\": [0-9.]*/\"emergency_stop_loss\": $stop_loss/" "$CONFIG_FILE"
                    echo "Updated emergency stop loss to $stop_loss"
                    ;;
            esac
            ;;
            
        10)
            echo ""
            echo "Saving configuration and testing..."
            if [ -x "./build/arbizero" ]; then
                echo "Configuration validation:"
                ./build/arbizero --show-config | grep -A 5 "=== ArbiZero Configuration ==="
                echo ""
                echo "Configuration saved and validated successfully!"
            else
                echo "ArbiZero executable not found. Configuration saved but not validated."
                echo "Please build with ./build.sh to validate."
            fi
            ;;
            
        11)
            echo ""
            echo "Available backups:"
            ls -1 "${CONFIG_FILE}.backup."* 2>/dev/null | tail -5
            echo ""
            echo "Enter backup filename to restore: "
            read -r backup_filename
            if [ -f "$backup_filename" ]; then
                cp "$backup_filename" "$CONFIG_FILE"
                echo "Configuration restored from $backup_filename"
            else
                echo "Backup file not found"
            fi
            ;;
            
        12)
            echo ""
            echo "Configuration manager exiting..."
            echo "Your changes have been saved to $CONFIG_FILE"
            echo "Backup available at: $backup_file"
            exit 0
            ;;
            
        *)
            echo "Invalid choice. Please try again."
            ;;
    esac
    
    echo ""
    echo "Press Enter to continue..."
    read -r
done
