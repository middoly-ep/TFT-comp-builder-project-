import optuna

# Kết nối thẳng vào file database đang chạy
study = optuna.load_study(
    study_name="tft_all_costs_study", 
    storage="sqlite:///tft_optuna.db"
)

print("\n" + "="*40)
print(f"TỔNG SỐ VÒNG ĐÃ CHẠY: {len(study.trials)}")
print(f"ĐIỂM CAO NHẤT HIỆN TẠI: {study.best_value}")
print("BỘ THÔNG SỐ TỐI ƯU NHẤT:")
for key, value in study.best_params.items():
    print(f"  {key}: {value}")
print("="*40 + "\n")