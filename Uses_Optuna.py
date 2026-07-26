import optuna
import subprocess

# KHAI BÁO NHIỀU COMP META CÙNG LÚC THEO PHÂN LOẠI
# Sử dụng Dictionary để phân loại rõ Meta nào thuộc comp_type nào.
# 1: Reroll 1-cost | 2: Reroll 2-cost | 3: Reroll 3-cost | 4: Fast 8 4-cost | 5: Exodia
TARGET_METAS = {
    1: [
        # Meta Reroll 1 tien
        ["KogMaw", "ChoGath", "Caitlyn", "Malphite", "Neeko", "Illaoi", "Lillia"]
    ],
    4: [
        # Meta 4 Dau Si - 4 Toan Cuop xoay quanh Carry 4 tien
        ["Tahm Kench", "Sylas", "Kobuko", "RekSai", "Kayn", "Yone", "KhaZix", "Qiyana"]
    ],
    5: [
        # Meta Exodia 5 tien (Form cap 9)
        ["Hwei", "Udyr", "Azir", "Xayah", "Rakan", "Wukong", "Ornn", "Annie", "Soraka"]
    ]
}

def evaluate_output(stdout_data):
    score = 0
    lines = stdout_data.split('\n')
    
    # Khởi tạo kho chứa kết quả từ C++ phân loại theo comp_type
    generated_comps = {1: [], 2: [], 3: [], 4: [], 5: []}
    current_comp_type = 1
    
    for line in lines:
        line = line.strip()
        
        # Bắt tín hiệu chuyển đổi comp_type từ C++
        if line.startswith("COMP_TYPE:"):
            current_comp_type = int(line.split(':')[1])
            continue
            
        if "|" not in line:
            continue
            
        # Tách lấy danh sách tướng và lưu vào đúng nhóm
        parts = line.split('|')
        champs = set(parts[1].split(','))
        generated_comps[current_comp_type].append(champs)
        
    # Chấm điểm đối chiếu theo đúng phân loại
    for comp_type, metas in TARGET_METAS.items():
        for target_meta in metas:
            target_set = set(target_meta)
            best_match_count = 0
            
            # Chỉ mang kết quả của comp_type tương ứng ra so sánh
            for gen_comp in generated_comps[comp_type]:
                match_count = len(target_set.intersection(gen_comp))
                if match_count > best_match_count:
                    best_match_count = match_count
                    
            if best_match_count >= len(target_set) - 1: 
                score += 100
            elif best_match_count >= len(target_set) - 3:
                score += 20
                
    return score

def objective(trial):
    # Mảng điểm Local & Global Traits (11 phần tử, mốc 0 luôn = 0)
    local_traits = [0] + [trial.suggest_int(f"local_{i}", 0, 300) for i in range(1, 11)]
    global_traits = [0] + [trial.suggest_int(f"global_{i}", 0, 400) for i in range(1, 11)]
    
    # Mảng điểm Tướng
    champs_score = []
    for comp_type in range(1, 6):
        cost_scores = [0] + [trial.suggest_int(f"champ_score_{comp_type}_{cost}", -30, 50) for cost in range(1, 6)]
        champs_score.extend(cost_scores)
        
    # Mảng các loại phạt
    max_orphan = [0] + [trial.suggest_int(f"max_orphan_{i}", 0, 5) for i in range(1, 6)]
    orphan_penalty = [0] + [trial.suggest_int(f"orphan_pen_{i}", 0, 30) for i in range(1, 6)]
    diff_penalty = [0] + [trial.suggest_int(f"diff_pen_{i}", 0, 30) for i in range(1, 6)]
    excess_penalty = [0] + [trial.suggest_int(f"excess_pen_{i}", 0, 30) for i in range(1, 6)]
    mix_damage = [0] + [trial.suggest_int(f"mix_dmg_{i}", 0, 30) for i in range(1, 6)]
    
    # Gộp thành chuỗi đối số
    full_args = local_traits + global_traits + champs_score + max_orphan + \
                orphan_penalty + diff_penalty + excess_penalty + mix_damage
                
    str_args = [str(x) for x in full_args]

    # Gọi C++
    executable_path = "./TFT_comps_builder_Static_Pool.exe" 
    
    try:
        # Nới lỏng thời gian chạy lên 500 giây
        result = subprocess.run([executable_path] + str_args, capture_output=True, text=True, timeout=500)
        fitness_score = evaluate_output(result.stdout)
        
    except subprocess.TimeoutExpired:
        # Nếu treo quá 500s thì đánh trượt
        return 0 
        
    return fitness_score

if __name__ == "__main__":
    print("BAT DAU KHOI DONG AI OPTUNA...")
    
    study = optuna.create_study(direction="maximize")
    
    # Đặt số vòng lặp lớn để AI có đủ thời gian quét
    study.optimize(objective, n_trials=3000)
    
    print("\n====================================")
    print("QUAS TRINH HOC DA HOAN TAT!")
    print("Bo thong so tot nhat Meta nay la:")
    print(study.best_params)
    print("Diem danh gia cao nhat: ", study.best_value)