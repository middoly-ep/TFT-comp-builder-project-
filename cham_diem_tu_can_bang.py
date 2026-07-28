import subprocess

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
# -------------------------------------------------------------------

if __name__ == "__main__":
    print("DANG CHAM DIEM BO THONG SO THU CONG...")

    # 1. Điền mảng điểm TỘC HỆ ông tự thiết kế (đủ 11 phần tử)
    local_traits = [0, 10, 25, 45, 70, 100, 130, 165, 200, 200, 200] 
    global_traits = [0, 20, 35, 50, 80, 100, 130, 165, 200, 200, 200]

    # 2. Điền mảng điểm TƯỚNG (Du 36 phần tử = 6 hàng x 6 cột)
    champs_score = [
        0, 0, 0, 0, 0, 0,       # Padding
        0, 25, 15, 0, -8, -15, # Form 1-cost
        0, 17, 25, 10, -4, -15, # Form 2-cost
        0, 0, 17, 25, 5, -5, # Form 3-cost
        0, 0, 7, 22, 32, 7,  # Form 4-cost
        0, -5, 0, 12, 25, 35  # Form 5-cost (Vi du buff manh 5 tien)
    ]
    
    # 3. Điền mảng ĐIỂM PHẠT VÀ MỒ CÔI (Đủ 6 phần tử mỗi mảng)
    max_orphan = [0, 2, 2,  1,  2,  2]
    orphan_penalty = [0, 3, 3, 10,  6,  6]
    diff_penalty = [0, 3, 4, 13, 15, 10]
    excess_penalty = [0, 15, 15, 15, 15, 15]
    mix_damage = [0, 15, 15, 15, 15, 10]

    # Gộp toàn bộ thành một mảng 1 chiều như format C++ cần
    full_args = local_traits + global_traits + champs_score + max_orphan + \
                orphan_penalty + diff_penalty + excess_penalty + mix_damage

    # Ép kiểu sang chuỗi để truyền vào file .exe
    str_args = [str(x) for x in full_args]

    # Gọi trực tiếp C++ chỉ 1 lần duy nhất
    executable_path = "./TFT_comps_builder_FILE_FOR_OPTUNA_TO_CALL.exe" 
    
    try:
        result = subprocess.run([executable_path] + str_args, capture_output=True, text=True, timeout=500)
        score = evaluate_output(result.stdout)
        
        print("\n" + "="*40)
        print(f" HOÀN TẤT CHẤM ĐIỂM!")
        print(f" ĐIỂM SỐ BỘ MANUAL ĐẠT ĐƯỢC: {score}")
        print("="*40 + "\n")
        
    except subprocess.TimeoutExpired:
        print("\n[LỖI] Thuật toán C++ chạy quá lâu (Timeout). Hãy kiểm tra lại logic cắt tỉa!")