import optuna
import subprocess

# Ong tu dien them cac form Meta cua 1, 2, 4, 5 tien vao day nhe
TARGET_METAS = {
    1: [
        ["Cho'Gath", "Ezreal", "Lissandra", "Pantheon", "Milio"],
        ["Aatrox", "Caitlyn", "Jax", "Twisted Fate", "Talon"],
        ["Cho'Gath", "Lissandra", "Kai'Sa", "Mordekaiser", "Pantheon"],
        ["Cho'Gath", "Briar", "Rek'Sai", "Bel'Veth", "Akali"]
    ],
    2: [
        ["Briar", "Rek'Sai", "Bel'Veth", "Akali", "Jinx", "Maokai"],
        ["Gragas", "Jinx", "Pyke", "Maokai", "Rhaast", "Kindred"],
        ["Leona", "Mordekaiser", "Zoe", "Viktor", "Miss Fortune_Conduit", "Diana"],
        ["Gragas", "Meepsie", "Gwen", "Pantheon", "Pyke", "Riven"]
    ],
    3: [
        ["Nasus", "Teemo", "Gwen", "Ornn", "Samira", "Nami", "Blitzcrank"],
        ["Aatrox", "Twisted Fate", "Jax", "Milio", "Pantheon", "Maokai", "Lulu"],
        ["Aatrox", "Bel'Veth", "Maokai", "Rhaast", "Urgot", "Miss Fortune_Challenger", "Ornn"],
        ["Lulu", "Miss Fortune_Replicator", "Ornn", "Maokai", "Aatrox", "Pantheon", "Nami"],
        ["Lissandra", "Meepsie", "Mordekaiser", "Pyke", "Illaoi", "Viktor", "Nami"],
        ["Aatrox", "Gragas", "Rhaast", "Maokai", "Miss Fortune_Conduit", "Ornn", "Viktor"],
        ["Meepsie", "Mordekaiser", "Aurora", "Illaoi", "Viktor", "Karma", "Sona"],
        ["Leona", "Jinx", "Meepsie", "Aurora", "Diana", "Illaoi", "LeBlanc"]
    ],
    4: [
        ["Nami", "Gwen", "Pantheon", "Ornn", "Riven", "Nunu", "Tahm Kench", "Blitzcrank"],
        ["Aatrox", "Jax", "Maokai", "Rhaast", "Nunu", "Tahm Kench", "Xayah", "Samira"],
        ["Meepsie", "Mordekaiser", "Illaoi", "Aurelion Sol", "Karma", "Nunu", "Sona", "Blitzcrank"],
        ["Lissandra", "Meepsie", "Illaoi", "Karma", "LeBlanc", "Morgana", "Blitzcrank", "Sona"],
        ["Leona", "Meepsie", "Mordekaiser", "Zoe", "Illaoi", "Karma", "LeBlanc", "Nunu"],
        ["Aatrox", "Caitlyn", "Akali", "Bel'Veth", "Maokai", "Tahm Kench", "Kindred", "Morgana"],
        ["Bel'Veth", "Gragas", "Maokai", "Urgot", "Kindred", "Master Yi", "Tahm Kench", "Fiora"],
        ["Poppy", "Meepsie", "Milio", "Fizz", "The Mighty Mech", "Riven", "Corki", "Rammus"],
        ["Lissandra", "Meepsie", "Illaoi", "Karma", "Nami", "Nunu", "Morgana", "The Mighty Mech"]
    ],
    5: [
        ["Aatrox", "Akali", "Rhaast", "Nunu", "Shen", "Blitzcrank", "Fiora", "Graves", "Vex"],
        ["Meepsie", "Mordekaiser", "Illaoi", "Rhaast", "Karma", "Nunu", "Blitzcrank", "Bard", "Sona"],
        ["Gnar", "Mordekaiser", "Rammus", "Blitzcrank", "Graves", "Morgana", "Shen", "Bard", "Jhin"]
    ]
}

def evaluate_output(stdout_data):
    score = 0
    lines = stdout_data.split('\n')
    
    generated_comps = {1: [], 2: [], 3: [], 4: [], 5: []}
    current_comp_type = 1
    
    for line in lines:
        line = line.strip()
        if line.startswith("COMP_TYPE:"):
            current_comp_type = int(line.split(':')[1])
            continue
            
        if "|" not in line:
            continue
            
        parts = line.split('|')
        champs = set(parts[1].split(','))
        generated_comps[current_comp_type].append(champs)
        
    for comp_type, metas in TARGET_METAS.items():
        if not metas:
            continue
            
        for target_meta in metas:
            target_set = set(target_meta)
            best_match_count = 0
            
            for gen_comp in generated_comps[comp_type]:
                match_count = len(target_set.intersection(gen_comp))
                if match_count > best_match_count:
                    best_match_count = match_count
            
            # Logic tinh diem theo ty le phan tram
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
    # MẢNG ĐIỂM LOCAL TRAITS (Khoảng nhảy 0-30)
    local_traits = [0]
    current_local = 0
    for i in range(1, 11):
        current_local += trial.suggest_int(f"local_delta_{i}", 0, 30)
        local_traits.append(current_local)
        
    # MẢNG ĐIỂM GLOBAL TRAITS (Khoảng nhảy 0-30)
    global_traits = [0]
    current_global = 0
    for i in range(1, 11):
        current_global += trial.suggest_int(f"global_delta_{i}", 0, 30)
        global_traits.append(current_global)
    
    # MẢNG ĐIỂM TƯỚNG (Mở khóa toàn bộ 5 form từ 1-cost đến 5-cost)
    champs_score = [] # Token (0)
    for comp_cost in range(1, 6):
        champs_score.append(0) # Pad so 0 o vi tri index 0 cua moi row
        for unit_cost in range(1, 6):
            champs_score.append(trial.suggest_int(f"champ_score_{comp_cost}_{unit_cost}", -30, 50))
        
    # MẢNG ĐIỂM PHẠT (Mở khóa toàn bộ 5 form)
    max_orphan = [0] + [trial.suggest_int(f"max_orphan_{c}", 0, 3) for c in range(1, 6)]
    orphan_penalty = [0] + [trial.suggest_int(f"orphan_pen_{c}", 0, 30) for c in range(1, 6)]
    diff_penalty = [0] + [trial.suggest_int(f"diff_pen_{c}", 0, 20) for c in range(1, 6)]
    excess_penalty = [0] + [trial.suggest_int(f"excess_pen_{c}", 0, 30) for c in range(1, 6)]
    mix_damage = [0] + [trial.suggest_int(f"mix_dmg_{c}", 0, 30) for c in range(1, 6)]
    
    # Gộp thành chuỗi tham số
    full_args = local_traits + global_traits + champs_score + max_orphan + \
                orphan_penalty + diff_penalty + excess_penalty + mix_damage
                
    str_args = [str(x) for x in full_args]

    # SUA LAI THANH TEN FILE CHAY TONG CUA ONG
    executable_path = "./TFT_comps_builder_FILE_FOR_OPTUNA_TO_CALL.exe" 
    
    try:
        # Chay ca 5 form cung luc se kha nang, tang timeout len 5 phut (300 giay)
        result = subprocess.run([executable_path] + str_args, capture_output=True, text=True, timeout=500)
        fitness_score = evaluate_output(result.stdout)
    except subprocess.TimeoutExpired:
        return 0 
        
    return fitness_score

if __name__ == "__main__":
    print("BAT DAU KHOI DONG AI OPTUNA - CHAY ALL FORMS...")
    
    # Tao hoac ket noi vao database SQLite
    study = optuna.create_study(
        study_name="tft_all_costs_study", 
        storage="sqlite:///tft_optuna.db", 
        load_if_exists=True, 
        direction="maximize"
    )
    
    # So luong vong lap cho moi terminal
    study.optimize(objective, n_trials=200)
    
    print("\n====================================")
    print("QUAS TRINH HOC DA HOAN TAT!")
    print("Bo thong so tot nhat la:")
    print(study.best_params)
    print("Diem danh gia cao nhat: ", study.best_value)