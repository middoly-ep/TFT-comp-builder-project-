#include <bits/stdc++.h>
#include <cstdlib>

using namespace std;

//Read input structs and algorithms
enum Form_type{
    REROLL_1_COST = 1,
    REROLL_2_COST = 2,
    REROLL_3_COST = 3,
    LV8_4_COST = 4,
    EXODIA_5_COST = 5
};

struct champ{
    int id;
    int cost;
    string name;
    vector<int> traits;
    string role;
    string base_name;
    int size = 1;
    vector<int> links;
};

struct trait{
    string name;
    vector<int> thresholds;
    string type;
};

//SCORE RULES - Da bo 'const' de Optuna co the ghi de thong so
vector<int> local_traits_score = {0, 10, 25, 45, 70, 100, 130, 165, 200, 200, 200};
vector<int> global_traits_score = {0, 20, 35, 50, 80, 100, 130, 165, 200, 200, 200};
//score for champs cost 0 - 1 - 2 - 3 - 4 - 5 costs
vector<vector<int>> champs_score = {  {}, // Token for type = 0
                                            {0, 25, 15, 0, -8, -15},    //reroll 1-cost, type = 1
                                            {0, 17, 25, 10, -4, -15},     //reroll 2-cost, type = 2
                                            {0, 0, 17, 25, 5, -5},      //reroll 3-cost, type = 3
                                            {0, 0, 7, 22, 32, 7},     //fast 8 4-cost, type = 4
                                            {0, -5, 0, 12, 25, 35}};     //exodia 9-5, type = 5
// Config he so phat theo tung loai form bai: {Token, 1-cost, 2-cost, 3-cost, 4-cost, 5-cost}
vector<int> max_orphan_allowed =    {0, 2, 2,  1,  2,  2}; 
vector<int> orphan_penalty_weight = {0, 3, 3, 10,  6,  6};
vector<int> diff_penalty_weight =   {0, 3, 4, 13, 15, 10};
vector<int> excess_trait_penalty =  {0, 15, 15, 15, 15, 15}; 
vector<int> mix_damage_penalty =    {0, 15, 15, 15, 15, 10}; 

vector<champ> champ_list;
vector<trait> trait_list;
unordered_map<string, int> trait_ids;
int number_of_champs;

vector<string> split_string(string s){
    s += " - ";
    vector<string> res;
    int start = 0;
    int end = s.find(" - ");

    while (end != string::npos){
        res.push_back(s.substr(start, end - start));
        start = end + 3;
        end = s.find(" - ", start);
    }
    return res;
}

void read_traits_data(int set){
    string filename = "set" + to_string(set) + "_traits.txt";
    int current_id = 0;

    ifstream file(filename);

    if (!file.is_open()){
        cout << "Can't open traits file";
        return;
    }

    string line;
    while (getline(file, line)){
        if (line == "") continue;
        vector<string> data = split_string(line);
        trait tmp;
        tmp.name = data[0];
        trait_ids[tmp.name] = current_id++;
        tmp.type = data[1];
        for (int i = 2; i < data.size(); i++){
            tmp.thresholds.push_back(stoi(data[i]));
        }
        trait_list.push_back(tmp);
    }
    return;
}

void read_champs_data(int set){
    string filename = "set" + to_string(set) + "_champs.txt";
    ifstream file(filename);
    int current_id = 0;

    if (!file.is_open()){
        cout << "Can't open champs file";
        return;
    }

    string line;
    while (getline(file, line)){
        if (line == "") continue;
        vector<string> data = split_string(line);
        champ tmp;
        tmp.id = current_id++;
        tmp.cost = stoi(data[0]);
        tmp.name = data[1];
        for (int i = 2; i < 5; i++) if (data[i] != "Null") tmp.traits.push_back(trait_ids[data[i]]);
        tmp.role = data[5];
        if (tmp.name.find("_") != string::npos) tmp.base_name = tmp.name.substr(0, tmp.name.find("_"));
        else tmp.base_name = tmp.name;
        champ_list.push_back(tmp);
    }
    return;
}

void build_graph() {
    for (int i = 0; i < number_of_champs; i++) {
        for (int j = i + 1; j < number_of_champs; j++) {
            if (champ_list[i].name.find("_Token") != string::npos || champ_list[j].name.find("_Token") != string::npos){
                continue;
            }

            bool check = false;
            
            for (const auto& trait_i : champ_list[i].traits) {
                for (const auto& trait_j : champ_list[j].traits) {
                    if (trait_i == trait_j) {
                        check = true;
                        break;
                    }
                }
                if (check) break;
            }
            
            if (check) {
                champ_list[i].links.push_back(j);
                champ_list[j].links.push_back(i);
            }
        }
    }

    for (int i = 0; i < number_of_champs; i++){
        if (champ_list[i].name.find("_Token") != string::npos){
            champ_list[i - 1].links.push_back(i);
        }
    }
}

//Build comps structs and algorithms

struct comp_result{
    bitset<128> comp;
    int score;    
};
vector<comp_result> top_comps[6];
int top;

void try_push_comp(const bitset<128>& comp, int score, int comp_type, int level) {
    auto& q = top_comps[comp_type];
    
    if (q.size() == top && score <= q.back().score) return;

    int similarity_threshold = level - 2; 
    for (auto it = q.begin(); it != q.end(); ++it) {
        if ((it->comp & comp).count() >= similarity_threshold) {
            if (score > it->score) {
                q.erase(it);
                break; 
            } else {
                return;
            }
        }
    }

    q.push_back({comp, score});
    sort(q.begin(), q.end(), [](const comp_result& a, const comp_result& b) {
        return a.score > b.score;
    });

    if (q.size() > top) q.pop_back();
}

int calculate_score(const bitset<128>& comp, int comp_type, int diff){
    int score = 0;
    int trait_activated[100] = {0};
    
    // Khai bao bien track carry
    int nums_carry_AD = 0;
    int nums_carry_AP = 0;

    for (int i = 0; i < number_of_champs; i++){
        if (comp.test(i)){
            score += champs_score[comp_type][champ_list[i].cost];
            for (int x : champ_list[i].traits) trait_activated[x]++;
            
            // Dem so luong AD/AP. Role "Carry" (nhu Riven) se bi bo qua
            if (champ_list[i].role == "Carry_AD") nums_carry_AD++;
            else if (champ_list[i].role == "Carry_AP") nums_carry_AP++;
        }
    }

    int total_orphans = 0;
    for (int i = 0; i < trait_list.size(); i++){
        if (trait_activated[i] > 0){
            int num = trait_activated[i];
            auto it = upper_bound(trait_list[i].thresholds.begin(), trait_list[i].thresholds.end(), num);
            
            // Xu ly he mo coi: Cong tong SO LUONG TUONG bi ket lai
            if (it == trait_list[i].thresholds.begin()){
                total_orphans += num; 
                continue;
            }
            it--;
            if (trait_list[i].type == "Local"){
                score += local_traits_score[*it];
            }
            else{
                score += global_traits_score[*it];
            }
            // Phat thua tuong trong 1 he da kich hoat
            score -= excess_trait_penalty[comp_type] * (num - *it); 
        }
    }
    
    // Ap dung an phat tuong mo coi neu vuot qua han muc cho phep
    if (total_orphans > max_orphan_allowed[comp_type]) {
        score -= orphan_penalty_weight[comp_type] * (total_orphans - max_orphan_allowed[comp_type]);
    }

    // Ap dung an phat lech form Tank - Carry
    score -= diff_penalty_weight[comp_type] * abs(diff);
    
    // An phat mix sat thuong AD/AP
    int minority_carry = min(nums_carry_AD, nums_carry_AP);
    score -= mix_damage_penalty[comp_type] * minority_carry; 

    return score;
}

bool is_valid_tank(int carry_cost, int tank_cost){
    if (carry_cost == 1) return tank_cost == 1 || tank_cost == 2;
    if (carry_cost == 2) return tank_cost >= 1 && tank_cost <= 3;
    if (carry_cost == 3) return tank_cost == 2 || tank_cost == 3;
    if (carry_cost == 4) return tank_cost == 3 || tank_cost == 4;
    if (carry_cost == 5) return tank_cost == 4 || tank_cost == 5;
    return false;
}

void backtrack(bitset<128> &current_comp, int comp_type, int level, const vector<int>& potential_pool, int start_index, int diff, int main_carry, int main_tank){
    static long long node_counter = 0; // Chuyen sang long long de chong tran so neu vuot 2 ty
    node_counter++;
    
    // Da comment lai de Python khong bi ngap trong log
    // if (node_counter % 1000000 == 0) {
    //     cout << "Da duyet qua " << node_counter << " to hop..." << endl;
    // }

    // Chan lech diff cong thu qua nang
    if (abs(diff) - (level - (int)current_comp.count()) > (level / 3)) return;
    if (current_comp.count() > level) return;
    
    // Du form thi tinh diem
    if (current_comp.count() == level){
        int score = calculate_score(current_comp, comp_type, diff);
        try_push_comp(current_comp, score, comp_type, level);
        return;
    }

    int current_pool_size = potential_pool.size();
    for (int i = start_index; i < current_pool_size; i++){
        int next_champ = potential_pool[i];
        //Skip same cost carry with smaller ID, they have been counted before
        bool is_same_tier_carry = ((champ_list[next_champ].role == "Carry" || champ_list[next_champ].role == "Carry_AD" || champ_list[next_champ].role == "Carry_AP") && champ_list[next_champ].cost == comp_type);
        if (is_same_tier_carry && next_champ < main_carry) continue;
        
        bool is_tank = (champ_list[next_champ].role == "Tank" && is_valid_tank(comp_type, champ_list[next_champ].cost));
        if (is_tank) {
            if (champ_list[next_champ].cost > champ_list[main_tank].cost) continue;
            if (champ_list[next_champ].cost == champ_list[main_tank].cost && next_champ < main_tank) continue;
        }

        current_comp.set(next_champ);
        int new_diff = (champ_list[next_champ].role == "Tank") ? diff + 1 : diff - 1;
        
        backtrack(current_comp, comp_type, level, potential_pool, i + 1, new_diff, main_carry, main_tank);

        current_comp.reset(next_champ);
    }
}

void build_comp(int comp_type){
    int level = 4 + comp_type;
    vector<int> carries;
    vector<int> tanks;
    for (champ& current_champ : champ_list){
        if ((current_champ.role == "Carry" || current_champ.role == "Carry_AD" || current_champ.role == "Carry_AP") && current_champ.cost == comp_type && current_champ.name.find("_Token") == string::npos){
            carries.push_back(current_champ.id);
        }
        if (current_champ.role == "Tank" && is_valid_tank(comp_type, current_champ.cost) && current_champ.name.find("_Token") == string::npos){
            tanks.push_back(current_champ.id);
        }
    }

    for (int main_carry : carries){
        for (int main_tank : tanks){
            bitset<128> current_comp;
            current_comp.set(main_tank);
            current_comp.set(main_carry);

            vector<int> potential_pool;
            bitset<128> in_pool;
            in_pool.set(main_tank);
            in_pool.set(main_carry);

            // Giai doan 1: Loang 1 buoc tu Carry va Tank
            for (int x : champ_list[main_carry].links){
                if (!in_pool.test(x) && champ_list[x].name.find("_Token") == string::npos){
                    if (champ_list[x].cost >= comp_type + 3) continue;
                    potential_pool.push_back(x);
                    in_pool.set(x);
                }
            }
            for (int x : champ_list[main_tank].links){
                if (!in_pool.test(x) && champ_list[x].name.find("_Token") == string::npos){
                    if (champ_list[x].cost >= comp_type + 3) continue;
                    potential_pool.push_back(x);
                    in_pool.set(x);
                }
            }

            // Giai doan 2: Gom cac he toc dang kich hoat trong gio hien tai
            bool active_traits[100] = {false};
            for (int i = 0; i < number_of_champs; i++){
                if (in_pool.test(i)){
                    for (int trait_id : champ_list[i].traits) {
                        active_traits[trait_id] = true;
                    }
                }
            }

            // Giai doan 3: Vot cac tuong co >= 2 he toc chung hoac la tuong doc nhat
            for (int i = 0; i < number_of_champs; i++){
                if (!in_pool.test(i) && champ_list[i].name.find("_Token") == string::npos){

                    if (champ_list[i].cost >= comp_type + 3) continue;

                    int shared_traits = 0;
                    for (int trait_id : champ_list[i].traits){
                        if (active_traits[trait_id]) shared_traits++;
                    }
                    
                    if (shared_traits >= 2 || champ_list[i].traits.size() == 1) {
                        potential_pool.push_back(i);
                        in_pool.set(i);
                    }
                }
            }

            // Truyen gio tinh vao de quy
            backtrack(current_comp, comp_type, level, potential_pool, 0, 0, main_carry, main_tank);
        }
    }
}

// Ham in da duoc toi uu de Python doc data cuc nhanh
void print_comp(const bitset<128>& comp, int score){
    cout << score << "|";
    bool first = true;
    for (int i = 0; i < number_of_champs; i++){
        if (comp.test(i)){
            if (!first) cout << ",";
            cout << champ_list[i].name;
            first = false;
        }
    }
    cout << "\n";
}

void print_chosen_comps(){
    for (int comp_type = REROLL_1_COST; comp_type <= EXODIA_5_COST; comp_type++){
        if (top_comps[comp_type].empty()) continue;
        
        cout << "COMP_TYPE:" << comp_type << "\n";
        for (const auto& x : top_comps[comp_type]){
            print_comp(x.comp, x.score);
        }
    }
}

int main(int argc, char* argv[]){
    // Nhan tham so tu Python/Optuna truyen vao
    if (argc > 1) {
        int arg_idx = 1;
        
        // Ham lambda ho tro nap mang 1 chieu
        auto parse_1d = [&](vector<int>& vec) {
            for (int i = 0; i < vec.size() && arg_idx < argc; ++i) {
                vec[i] = atoi(argv[arg_idx++]);
            }
        };
        
        // Ham lambda ho tro nap mang 2 chieu (danh cho champs_score)
        auto parse_2d = [&](vector<vector<int>>& vec2d) {
            for (int i = 0; i < vec2d.size(); ++i) {
                for (int j = 0; j < vec2d[i].size() && arg_idx < argc; ++j) {
                    vec2d[i][j] = atoi(argv[arg_idx++]);
                }
            }
        };

        // Nap toan bo tham so theo dung thu tu khai bao
        parse_1d(local_traits_score);
        parse_1d(global_traits_score);
        parse_2d(champs_score);
        parse_1d(max_orphan_allowed);
        parse_1d(orphan_penalty_weight);
        parse_1d(diff_penalty_weight);
        parse_1d(excess_trait_penalty);
        parse_1d(mix_damage_penalty);
    }

    //input read
    top = 30;
    read_traits_data(17);
    
    read_champs_data(17);
    number_of_champs = champ_list.size();
    build_graph();

    // Chay danh gia toan cuc cho moi loai form bai
    for (int i = REROLL_1_COST; i <= EXODIA_5_COST; ++i) {
        build_comp(i);
    }
    
    print_chosen_comps();
    
    // Da xoa lenh system("pause") de AI tu dong chay vong lap tiep theo
    return 0;
}