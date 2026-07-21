#include <bits/stdc++.h>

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
};

const vector<int> local_traits_score = {0, 10, 30, 45, 90, 130, 180, 250, 300, 300, 300};
const vector<int> global_traits_score = {0, 20, 40, 55, 90, 130, 180, 250, 300, 300, 300};
//score for champs cost 0 - 1 - 2 - 3 - 4 - 5 costs
const vector<vector<int>> champs_score = {  {0, 40, 25, 15, 0, -20},    //reroll 1-cost, type = 0
                                            {0, 20, 40, 25, 10, 0},     //reroll 2-cost, type = 1
                                            {0, 5, 20, 35, 20, 5},      //reroll 3-cost, type = 2
                                            {0, 5, 10, 15, 32, 20},     //fast 8 4-cost, type = 3
                                            {0, 0, 0, 15, 30, 32}};     //exodia 9-5, type = 4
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

void read_trais_data(int set){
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
struct comp_cmp{
    bool operator()(const comp_result &a, const comp_result &b) const{
        return a.score > b.score;
    }
};
priority_queue<comp_result, vector<comp_result>, comp_cmp> top_comps[6];

int calculate_score(const bitset<128>& comp){
    
}

void backtrack(bitset<128> &current_comp, int comp_type, int level, vector<int>& potential_pool, bitset<128>& in_pool, int start_index){

}

bool is_valid_tank(int carry_cost, int tank_cost){
    if (carry_cost == 1) return tank_cost == 1 || tank_cost == 2;
    if (carry_cost == 2) return tank_cost >= 1 && tank_cost <= 3;
    if (carry_cost == 3) return tank_cost == 2 || tank_cost == 3;
    if (carry_cost == 4) return tank_cost == 3 || tank_cost == 4;
    if (carry_cost == 5) return tank_cost == 4 || tank_cost == 5;
    return false;
}

void build_comp(int comp_type){
    int level = 4 + comp_type;
    vector<int> carries;
    vector<int> tanks;
    for (champ& current_champ : champ_list){
        if (current_champ.role == "Carry" && current_champ.cost == comp_type){
            carries.push_back(current_champ.id);
        }
        if (current_champ.role == "Tank" && is_valid_tank(comp_type, current_champ.cost)){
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
        for (int i = 0; i < number_of_champs; i++){
            if (champ_list[i].traits.size() == 1 && !in_pool.test(i) && champ_list[i].name.find("_Token") == string::npos){
                potential_pool.push_back(i);
                in_pool.set(i);
            }
        }
        backtrack(current_comp, comp_type, level, potential_pool, in_pool, 0);
    }
    }
}

int main(){
    read_trais_data(17);
    
    read_champs_data(17);
    number_of_champs = champ_list.size();
    build_graph();
    
}