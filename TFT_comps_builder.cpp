#include <bits/stdc++.h>

using namespace std;

struct champ{
    int id;
    int cost;
    string name;
    vector<string> traits;
    string role;
    string base_name;
    int size = 1;
    vector<int> links;
};

struct trait{
    string name;
    vector<int> thresholds;
};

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

void read_champs_data(int set, vector<champ>& champ_list){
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
        for (int i = 2; i < 5; i++) if (data[i] != "Null") tmp.traits.push_back(data[i]);
        tmp.role = data[5];
        if (tmp.name.find("_") != string::npos) tmp.base_name = tmp.name.substr(0, tmp.name.find("_"));
        else tmp.base_name = tmp.name;
        champ_list.push_back(tmp);
    }
    return;
}

void read_trais_data(int set, vector<trait>& trait_list){
    string filename = "set" + to_string(set) + "_traits.txt";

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
        for (int i = 1; i < data.size(); i++){
            tmp.thresholds.push_back(stoi(data[i]));
        }
        trait_list.push_back(tmp);
    }
    return;
}

void build_graph(vector<champ>& champ_list) {
    int n = champ_list.size();
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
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
}

int main(){
    vector<champ> champ_list;
    read_champs_data(17, champ_list);
    build_graph(champ_list);
    vector<champ> carries;
    vector<champ> tanks;
    for (champ x : champ_list){
        if (x.role == "Carry") carries.push_back(x);
        else tanks.push_back(x);
    }

    vector<trait> trait_list;
    read_trais_data(17, trait_list);

    vector<int> local_traits_score = {0, 10, 30, 45, 120, 160, 200, 250, 300, 300, 300};
    vector<int> global_traits_score = {0, 20, 40, 55, 120, 160, 200, 250, 300, 300, 300};
    //score for champs cost 0 - 1 - 2 - 3 - 4 - 5 costs
    vector<vector<int>> champs_score = {{0, 40, 25, 15, 0, -20},    //reroll 1-cost
                                        {0, 20, 40, 25, 10, 0},     //reroll 2-cost 
                                        {0, 5, 20, 35, 20, 5},      //reroll 3-cost
                                        {0, 5, 10, 15, 32, 20},     //fast 8 4-cost
                                        {0, 0, 0, 15, 30, 32}};     //exodia 9-5

    a
}