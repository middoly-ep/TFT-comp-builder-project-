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

int main(){
    //read champs data input
    vector<champ> champ_list;
    read_champs_data(17, champ_list);
    for (auto curr_champ : champ_list){
        cout << curr_champ.id << " - " << curr_champ.cost << " - "<< curr_champ.name << " - ";
        for (auto s : curr_champ.traits){
            cout << s << " - ";
        }
        cout << curr_champ.role << " - " << curr_champ.base_name << " - " << curr_champ.size << endl;
    }


    //read traits data input
    vector<trait> trait_list;
    read_trais_data(17, trait_list);
    for (auto curr_trait : trait_list){
        cout << curr_trait.name;
        for (auto x : curr_trait.thresholds){
            cout << " - " << x;
        }
        cout << endl;
    }
}