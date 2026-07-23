#include <bits/stdc++.h>
#include <ext/pb_ds/assoc_container.hpp>

using namespace __gnu_pbds;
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

typedef gp_hash_table<bitset<128>, null_type, hash<bitset<128>>> fast_set;

const vector<int> local_traits_score =  {0, 10, 30, 55, 80, 120, 170, 230, 300, 300, 300};
const vector<int> global_traits_score = {0, 15, 45, 75, 90, 130, 180, 240, 300, 300, 300};
// Score for champs cost: {Token, 1-cost, 2-cost, 3-cost, 4-cost, 5-cost}
const vector<vector<int>> champs_score = {  
    {}, // Token for type = 0
    {0,  15,  10,   0,  -5, -20},   // Comp 1: 1-2 tien core. 3-4 kẹp tạm nhưng ít điểm. Cấm 5.
    {0,  10,  15,   5,  -5, -15},   // Comp 2: 2 tien core. 1 tien nhiều. 3 tien ok. 4-5 bị phạt.
    {0,   0,  10,  15,   5, -10},   // Comp 3: 3 tien core. 2 tien nhiều. 1 & 4 tien kẹp ít. 5 ko nên.
    {0, -10,   2,  10,  15,   8},   // Comp 4: 3-4 tien core. Bổ sung 5 tien (8đ) ưu tiên hơn 2 tien (2đ).
    {0, -15, -10,   5,  10,  15}    // Comp 5: 4-5 tien core. 3 tien bổ sung. 1-2 tien bị phạt nặng.
};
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
        for (int i = 1; i < data.size(); i++){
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

int calculate_score(const bitset<128>& comp, int comp_type){
    int score = 0;
    int trait_activated[100] = {0};
    for (int i = 0; i < number_of_champs; i++){
        if (comp.test(i)){
            score += champs_score[comp_type][champ_list[i].cost];
            for (int x : champ_list[i].traits) trait_activated[x]++;
        }
    }

    for (int i = 0; i < trait_list.size(); i++){
        if (trait_activated[i] > 0){
            int num = trait_activated[i];
            auto it = upper_bound(trait_list[i].thresholds.begin(), trait_list[i].thresholds.end(), num);
            if (it == trait_list[i].thresholds.begin()){
                score -= 15 * num;
                continue;
            }
            it--;
            score += local_traits_score[*it];
            score -= 15 * (num - *it);
        }
    }
    return score;
}
//Chưa cập nhật hệ nào local hệ nào global

bool is_valid_tank(int carry_cost, int tank_cost){
    if (carry_cost == 1) return tank_cost == 1 || tank_cost == 2;
    if (carry_cost == 2) return tank_cost >= 1 && tank_cost <= 3;
    if (carry_cost == 3) return tank_cost == 2 || tank_cost == 3;
    if (carry_cost == 4) return tank_cost == 3 || tank_cost == 4;
    if (carry_cost == 5) return tank_cost == 4 || tank_cost == 5;
    return false;
}

void backtrack(bitset<128> &current_comp, int comp_type, int level, vector<int>& potential_pool, bitset<128>& in_pool, int start_index, int diff, fast_set& visited, int main_carry, int main_tank){
    static int node_counter = 0;
    node_counter++;
    if (node_counter % 1000000 == 0) {
        cout << "Da duyet qua " << node_counter << " to hop..." << endl;
    }
    if (visited.find(current_comp) != visited.end()) return;
    if (current_comp.count() >= level - 3) visited.insert(current_comp);
    if (abs(diff) - (level - (int)current_comp.count()) > (level / 3)) return;
    if (current_comp.count() > level) return;
    if (current_comp.count() == level){
        int score = calculate_score(current_comp, comp_type);
        try_push_comp(current_comp, score, comp_type, level);
        return;
    }
    //Stop condition & push the higher score comps to heap

    int current_pool_size = potential_pool.size();
    for (int i = start_index; i < current_pool_size; i++){
        int next_champ = potential_pool[i];
        // Chặn trùng Carry chính
        bool is_same_tier_carry = (champ_list[next_champ].role == "Carry" && champ_list[next_champ].cost == comp_type);
        if (is_same_tier_carry && next_champ < main_carry) continue;
        // Chặn trùng Tank chính xác theo hàm is_valid_tank
        bool is_tank = (champ_list[next_champ].role == "Tank" && is_valid_tank(comp_type, champ_list[next_champ].cost));
        if (is_tank) {
            // Nếu nhặt được Tank xịn hơn (đắt tiền hơn) main_tank -> Nhường cho hạt giống xịn hơn xử lý
            if (champ_list[next_champ].cost > champ_list[main_tank].cost) continue;
            // Nếu cùng mức giá nhưng ID nhỏ hơn -> Nhánh này đã được duyệt từ trước
            if (champ_list[next_champ].cost == champ_list[main_tank].cost && next_champ < main_tank) continue;
        }
        int added_to_pool = 0;
        //Add champs that share traits with this new champ to pool
        for (int x : champ_list[next_champ].links){
            if (!in_pool.test(x)){
                potential_pool.push_back(x);
                in_pool.set(x);
                added_to_pool++;
            }
        }

        current_comp.set(next_champ);
        int new_diff = (champ_list[next_champ].role == "Tank") ? diff + 1 : diff - 1;
        backtrack(current_comp, comp_type, level, potential_pool, in_pool, i + 1, new_diff, visited, main_carry, main_tank);

        //Delete the champ added for new try
        current_comp.reset(next_champ);
        while (added_to_pool--){
            int tmp = potential_pool.back();
            potential_pool.pop_back();
            in_pool.reset(tmp);
        }
    }
}

void build_comp(int comp_type){
    fast_set visited;
    int level = 4 + comp_type;
    vector<int> carries;
    vector<int> tanks;
    for (champ& current_champ : champ_list){
        if (current_champ.role == "Carry" && current_champ.cost == comp_type && current_champ.name.find("_Token") == string::npos){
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

        for (int x : champ_list[main_carry].links){
            if (!in_pool.test(x)){
            potential_pool.push_back(x);
            in_pool.set(x);
            }
        }
        for (int x : champ_list[main_tank].links){
            if (!in_pool.test(x)){
            potential_pool.push_back(x);
            in_pool.set(x);
            }
        }
        /*for (int i = 0; i < number_of_champs; i++){
            if (champ_list[i].traits.size() == 1 && !in_pool.test(i) && champ_list[i].name.find("_Token") == string::npos){
                potential_pool.push_back(i);
                in_pool.set(i);
            }
        }*/
        backtrack(current_comp, comp_type, level, potential_pool, in_pool, 0, 0, visited, main_carry, main_tank);
    }
    }
}

void print_comp(const bitset<128>& comp, int order, int score){
    int traits_activated[100] = {0};
    cout << "-------- COMP NUMBER " << order << " ----------\n";
    cout << "SCORE = " << score << endl;
    for (int i = 0; i < number_of_champs; i++){
        if (comp.test(i)){
            cout << champ_list[i].name << "   ";
            for (int x : champ_list[i].traits) traits_activated[x]++;
        }
    }
    cout << endl;
    for (int i = 0; i < trait_list.size(); i++){
        int num = traits_activated[i];
        auto it = upper_bound(trait_list[i].thresholds.begin(), trait_list[i].thresholds.end(), num);
        if (it == trait_list[i].thresholds.begin()){
            continue;
        }
        it--;
        cout << trait_list[i].name << " - " << *it << endl;
    }
}

void print_chosen_comps(){
    int order = 1;
    
    for (int comp_type = REROLL_1_COST; comp_type <= EXODIA_5_COST; comp_type++){
        if (top_comps[comp_type].empty()) continue;
        
        cout << "\n========================================\n";
        cout << "    KET QUA CHO COMP TYPE ";
        if (comp_type == REROLL_1_COST) cout << "REROLL 1 COST";
        if (comp_type == REROLL_2_COST) cout << "REROLL 2 COST";
        if (comp_type == REROLL_3_COST) cout << "REROLL 3 COST";
        if (comp_type == LV8_4_COST) cout << "LEVEL 8 4-COST CARRY";
        if (comp_type == EXODIA_5_COST) cout << "EXODIA 9-5";
        cout << "\n========================================\n";

        for (const auto& x : top_comps[comp_type]){
            print_comp(x.comp, order++, x.score);
        }
    }
}

int main(){
    //input read
    top = 10;
    read_traits_data(17);
    
    read_champs_data(17);
    number_of_champs = champ_list.size();
    build_graph();

    build_comp(REROLL_3_COST);
    print_chosen_comps();
    system("pause");
}