import optuna
import subprocess

# Chỉ khai báo target meta cho form 3 tiền
TARGET_METAS = {
    3: [
        # Đội hình Reroll 3 tiền mẫu. 
        ["Nasus", "Teemo", "Gwen", "Ornn", "Samira", "Nami", "Blitzcrank"],
        ["Aatrox", "Twisted Fate", "Jax", "Milio", "Pantheon", "Maokai", "Lulu"],
        ["Aatrox", "Bel'Veth", "Maokai", "Rhaast", "Urgot", "Miss Fortune_Challenger", "Ornn"],
        ["Lulu", "Miss Fortune_Replicator", "Ornn", "Maokai", "Aatrox", "Pantheon", "Nami"],
        ["Lissandra", "Meepsie", "Mordekaiser", "Pyke", "Illaoi", "Viktor", "Nami"],
        ["Aatrox", "Gragas", "Rhaast", "Maokai", "Miss Fortune_Conduit", "Ornn", "Viktor"],
        ["Meepsie", "Mordekaiser", "Aurora", "Illaoi", "Viktor", "Karma", "Sona"],
        ["Leona", "Jinx", "Meepsie", "Aurora", "Diana", "Illaoi", "LeBlanc"]
    ]
} #

def evaluate_output(stdout_data):
    score = 0
    lines = stdout_data.split('\n') #[cite: 1]
    
    generated_comps = {1: [], 2: [], 3: [], 4: [], 5: []} #[cite: 1]
    current_comp_type = 1 #[cite: 1]
    
    for line in lines: #[cite: 1]
        line = line.strip() #[cite: 1]
        if line.startswith("COMP_TYPE:"): #[cite: 1]
            current_comp_type = int(line.split(':')[1]) #[cite: 1]
            continue #[cite: 1]
            
        if "|" not in line: #[cite: 1]
            continue #[cite: 1]
            
        parts = line.split('|') #[cite: 1]
        champs = set(parts[1].split(',')) #[cite: 1]
        generated_comps[current_comp_type].append(champs) #[cite: 1]
        
    for comp_type, metas in TARGET_METAS.items(): #[cite: 1]
        for target_meta in metas: #[cite: 1]
            target_set = set(target_meta) #[cite: 1]
            best_match_count = 0 #[cite: 1]
            
            for gen_comp in generated_comps[comp_type]: #[cite: 1]
                match_count = len(target_set.intersection(gen_comp)) #[cite: 1]
                if match_count > best_match_count: #[cite: 1]
                    best_match_count = match_count #[cite: 1]
            
            # Logic tinh diem theo ty le phan tram moi
            target_size = len(target_set)
            match_ratio = best_match_count / target_size if target_size > 0 else 0.0
            
            if match_ratio >= 1.0: 
                score += 100
            elif match_ratio >= 0.8:
                score += 70
            elif match_ratio >= 0.7:
                score += 40
            elif match_ratio >= 0.6:
                score += 15
                
    return score

def objective(trial):
    # MẢNG ĐIỂM LOCAL TRAITS (Cơ chế Delta: Khoảng nhảy từ 0 đến 30 điểm)
    local_traits = [0] #[cite: 1]
    current_local = 0 #[cite: 1]
    for i in range(1, 11): #[cite: 1]
        delta = trial.suggest_int(f"local_delta_{i}", 0, 30) #[cite: 1]
        current_local += delta #[cite: 1]
        local_traits.append(current_local) #[cite: 1]
        
    # MẢNG ĐIỂM GLOBAL TRAITS (Cơ chế Delta: Khoảng nhảy từ 0 đến 30 điểm)
    global_traits = [0] #[cite: 1]
    current_global = 0 #[cite: 1]
    for i in range(1, 11): #[cite: 1]
        delta = trial.suggest_int(f"global_delta_{i}", 0, 30) #[cite: 1]
        current_global += delta #[cite: 1]
        global_traits.append(current_global) #[cite: 1]
    
    # MẢNG ĐIỂM TƯỚNG: Chặn các mốc khác, chỉ cho AI tìm kiếm ở comp_type = 3
    champs_score = [0, 0, 0, 0, 0, 0] # Token (0) #[cite: 1]
    champs_score.extend([0, 25, 15, 0, -8, -15]) # 1-cost (1) #[cite: 1]
    champs_score.extend([0, 17, 25, 10, -4, -15]) # 2-cost (2) #[cite: 1]
    
    # comp_type 3: AI được phép thay đổi điểm của tướng từ 1-cost đến 5-cost
    champs_score.extend([0] + [trial.suggest_int(f"champ_score_3_{cost}", -30, 50) for cost in range(1, 6)]) #[cite: 1]
    
    champs_score.extend([0, 0, 7, 22, 32, 7]) # 4-cost (4) #[cite: 1]
    champs_score.extend([0, -5, 0, 12, 25, 35]) # 5-cost (5) #[cite: 1]
        
    # MẢNG ĐIỂM PHẠT: Giới hạn chặt từ 0 đến 30 cho comp_type = 3
    max_orphan = [0, 2, 2, trial.suggest_int("max_orphan_3", 0, 3), 2, 2] # Số lượng tướng mo coi tối đa vẫn giữ 0-5 #[cite: 1]
    orphan_penalty = [0, 3, 3, trial.suggest_int("orphan_pen_3", 0, 30), 6, 6] #[cite: 1]
    diff_penalty = [0, 3, 4, trial.suggest_int("diff_pen_3", 0, 30), 15, 10] #[cite: 1]
    excess_penalty = [0, 15, 15, trial.suggest_int("excess_pen_3", 0, 30), 15, 15] #[cite: 1]
    mix_damage = [0, 15, 15, trial.suggest_int("mix_dmg_3", 0, 30), 15, 10] #[cite: 1]
    
    # Gộp thành chuỗi tham số
    full_args = local_traits + global_traits + champs_score + max_orphan + \
                orphan_penalty + diff_penalty + excess_penalty + mix_damage #[cite: 1]
                
    str_args = [str(x) for x in full_args] #[cite: 1]

    executable_path = "./TFT_comps_builder_FILE_FOR_OPTUNA_TO_CALL_3costs.exe" #[cite: 1]
    
    try: #[cite: 1]
        # Form 3 tiền chạy nhẹ nhàng, timeout 100s
        result = subprocess.run([executable_path] + str_args, capture_output=True, text=True, timeout=100) #[cite: 1]
        fitness_score = evaluate_output(result.stdout) #[cite: 1]
    except subprocess.TimeoutExpired: #[cite: 1]
        return 0  #[cite: 1]
        
    return fitness_score #[cite: 1]

if __name__ == "__main__": #[cite: 1]
    print("BAT DAU KHOI DONG AI OPTUNA - TEST NHANH FORM 3 TIEN...") #[cite: 1]
    study = optuna.create_study(direction="maximize") #[cite: 1]
    
    # Số lượng vòng lặp đủ để dò ra kết quả qua đêm
    study.optimize(objective, n_trials=300) #[cite: 1]
    
    print("\n====================================") #[cite: 1]
    print("QUAS TRINH HOC DA HOAN TAT!") #[cite: 1]
    print("Bo thong so tot nhat cho Form 3 Tien la:") #[cite: 1]
    print(study.best_params) #[cite: 1]
    print("Diem danh gia cao nhat: ", study.best_value) #[cite: 1]