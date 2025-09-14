#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include<thread>
#include<atomic>
#include<vector>
#include<algorithm>
#include <mutex>
#include <condition_variable>
#include<fstream>
#include<sstream>
#include<iomanip>
#define server_port 30001
using namespace std;
class PLAYER{
private:
    int playerfd, start_valid = 0;
    sockaddr_in serverSocket;
    string Username;
    string game_port;
    void wait_for_invitation();
    void wait_in_room();
    void wait_in_public_room(int fd);
    bool recv_message; 
    string InviteMan;
    int in_room(string room_name, string game_type, string room_type);
    string request(string please);
    int list_room();
    void create_room(string room_name, string game_type, string room_type, string room_port);
    void game_server(int gameCient_fd, sockaddr_in clientAddr, string game_type);
    void game_client(string ip_port);
    vector<string> list_my_game();
    vector<string> list_game_from_server();
    void upload_game(string game);
    void download_game(string name);
    void modify_csv(string name, string descript);
public:
    PLAYER();
    void log_in();
    void display_online_status();
    int select_option();
    ~PLAYER(){
        close(playerfd);
    }
    condition_variable cv;
    mutex mtx;
    bool ready = false;
    vector<string>invitation_list;
};
int main(){
    PLAYER player;
    int logout = 1;
    while(true){
        if (logout) player.log_in();
        logout = player.select_option();
    }
    return 0;
}
void PLAYER::wait_in_public_room(int fd){
    while(true){
        cout << "Choose one option or just wait\n";
        cout << "1. Back to lobby\n";
        cout << "2. Start the game" << endl;
        cout << "I choose: ";
        string option;
        while(cin >> option){
            if (option!="1" && option!="2"){
                cout << "No this option. Choose again.\nI choose: ";
            }else break;
        }
        if (option == "1"){
            if (start_valid == 1) start_valid = 0;
            shutdown(fd, SHUT_RDWR);
            return;
        }else if (option == "2"){
            if (start_valid == 1) return;
            else cout << "Can not start game now since the room has not full." << endl;
            sleep(1);
        }

    }
}
void PLAYER::wait_in_room(){
    try{
        while (true){
            cout << "Choose one option or just wait\n";
            cout << "1. List available player\n";
            cout << "2. Invite player\n";
            cout << "3. Back to lobby\n";
            cout << "4. Start the game" << endl;
            cout << "I choose: ";
            string option;
            while(cin >> option){
                if (option!="1" && option != "2" && option != "3" && option!="4"){
                    cout << "No this option. Choose again.\nI choose: ";
                }else break;
            }
            if (option == "1"){
                string please = "list_player";
                cout << "--------------------------------------------------\n";
                send(playerfd, please.c_str(), please.size(), 0);
                {
                    unique_lock<mutex>lock(mtx);
                    cv.wait(lock, [&]{return ready; });
                }
                cout << "--------------------------------------------------\n\n";
                ready = false;
                sleep(1);
            }else if (option == "2"){
                // list the player first
                string please = "list_player";
                cout << "--------------------------------------------------\n";
                send(playerfd, please.c_str(), please.size(), 0);
                {
                    unique_lock<mutex>lock(mtx);
                    cv.wait(lock, [&]{return ready; });
                }
                cout << "--------------------------------------------------\n\n";
                ready = false;
                // select one to invite him/her
                string invited_one;
                cout << "Which one to invited? Type his/her name.\n";
                cin >> invited_one;
                string message = "invite " + invited_one;
                send(playerfd, message.c_str(), message.size(), 0);
                {
                    unique_lock<mutex>lock(mtx);
                    cv.wait(lock, [&]{return ready; });
                }
                ready = false;
            }else if (option == "3"){
                string please = "stop_waiting";
                send(playerfd, please.c_str(), please.size(), 0);
                ready = false;
                return;
            }else if (option == "4"){
                string please = "start_game";
                send(playerfd, please.c_str(), please.size(), 0);
                {
                    unique_lock<mutex>lock(mtx);
                    cv.wait(lock, [&]{return ready; });
                }
               
                if (start_valid==1){
                    return;
                }
                ready = false;
            }
            ready = false;
        }
    }catch (const std::exception& e) {
        cout << "Caught exception: " << e.what() << endl;
    } catch(...){}
}
void PLAYER::wait_for_invitation(){
    while (true){
        char buf[1024] = {0};
        int n = recv(playerfd, buf, sizeof(buf), 0);
        buf[n] = '\0';
        string message = string(buf, n);
        if (message == "tttt"){
            return;
        }else if (message == "new_status"){
            cout << "\033[2K\r";
            display_online_status();
            cout << flush << "Chat with others or type \"quit\" to exit the room: " << flush;
        }else if (message.substr(0, 4)== "chat"){
            message = message.substr(5);
            message += "\nChat with others or type \"quit\" to exit the room: ";
            cout << "\033[2K\r"  <<  message << flush;
        }else if (message.substr(0, 4)=="Invi"){
            message = message.substr(5);
            invitation_list.emplace_back(message);
            message += " Leave the chat room first then reply it.\nChat with others or type \"quit\" to exit the room: ";
            cout << "\033[2K\r"  <<  message << flush;
        }
    }
}
int PLAYER::in_room(string room_name, string game_type, string room_type){
    request("change_status in_room");
    string room_port;
    int gameServer_fd = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serverAddr, clientAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = 0; 

    // Bind the socket
    if (bind(gameServer_fd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        cerr << "Binding failed.\n";
        close(gameServer_fd);
        return 0;
    }

    // Retrieve the assigned port
    socklen_t addr_len = sizeof(serverAddr);
    if (getsockname(gameServer_fd, (struct sockaddr*)&serverAddr, &addr_len) == -1) {
        cerr << "Error retrieving port number.\n";
        close(gameServer_fd);
        return 0;
    }
    room_port = to_string(ntohs(serverAddr.sin_port));
    create_room(room_name, game_type, room_type, room_port);

    if (listen(gameServer_fd, 3) < 0) {
        cerr << "Listening fail" << endl;
        return 0;
    }
    start_valid = 0;
    if (room_type=="yes"){ //public room
        // waiting until someone join this room
        cout << "You are in room now. Waiting until someone join your public room.\n";
        cout << room_port << endl;
        socklen_t addr_len = sizeof(clientAddr);
        thread wait_in_public_room_thread(&PLAYER::wait_in_public_room, this, gameServer_fd);
        int ggameClient_fd = accept(gameServer_fd, (struct sockaddr*)&clientAddr, &addr_len);
        if (ggameClient_fd < 0) {
            wait_in_public_room_thread.join();
            close(gameServer_fd);
            return 0;
        }else start_valid = 1;
        cout << "One player enter this room. You can start game now." << endl;
        wait_in_public_room_thread.join();
        if (start_valid) game_server(ggameClient_fd, serverAddr, game_type);
        return 0;
    }else{ // private 
        // list player
        string please = "list_player";
        cout << "--------------------------------------------------\n";
        cout << request(please);
        cout << "--------------------------------------------------\n\n";
        request("change_status in_room");
        start_valid = 0;
        thread wait_in_room_thread(&PLAYER::wait_in_room, this);
        int gameClient_fd = -1;
        while(true){
            char buf[1024] = {0};
            int n = recv(playerfd, buf, sizeof(buf), 0);
            string message = string(buf);
            if (message.size()>3){
                if (message.substr(0,3)=="666"){
                    message = message.substr(3);
                }
            }
            if (message!="666"){
                {
                    lock_guard<mutex>lock(mtx);
                    if (message[0]=='O'){ // list player
                        cout << message;
                        request("change_status busy");
                        ready = true;
                        cv.notify_one();
                    }else if (message[0]=='S'){ // wrong name or he can not be invited
                        cout << message << endl;
                        ready = true;
                        cv.notify_one();
                    }else if (message == "stop_waiting"){
                        wait_in_room_thread.join();
                        return 0;
                    }else if (message == "start_game"){
                        start_valid = 1;
                        sleep(1);
                        ready = true;
                        cv.notify_one();
                    }else if (message == "start_game_deny"){
                        cout << "Can not start game now since the room has not full." << endl;
                        sleep(1);
                        ready = true;
                        cv.notify_one();
                        
                    }else if (message == "Invitation send."){
                        cout << message << endl;
                        sleep(1);
                        ready = true;
                        cv.notify_one();
                    }else{ // someone reply the invitation
                        cout << message << endl;
                        sleep(1);
                        if (message.substr(message.size()-2)!="no"){
                            socklen_t addr_len = sizeof(clientAddr);
                            int ggameClient_fd = accept(gameServer_fd, (struct sockaddr*)&clientAddr, &addr_len);
                            if (ggameClient_fd < 0) {
                                cerr << "Accept error" << endl;
                                return 0;
                            }
                            gameClient_fd = ggameClient_fd;
                            cout << "He had joined the room. You can start the game now." << endl;
                        }
                        sleep(1);
                        cout << "Choose one option or just wait\n";
                        cout << "1. List available player\n";
                        cout << "2. Invite player\n";
                        cout << "3. Back to lobby\n";
                        cout << "4. Start the game\n";
                        cout << "I choose: " << flush;
                    }
                    
                }
                if (start_valid==1){
                    wait_in_room_thread.join();
                    game_server(gameClient_fd, serverAddr, game_type);
                    return 0;
                }
                
            }
           
        }
        
    }
    return 0;
}
string PLAYER::request(string please){
    char buf[1024] = {0};
    while(true) {
        int i = recv(playerfd, buf, sizeof(buf), MSG_DONTWAIT);
        if (i == -1) break;
    }
    send(playerfd, please.c_str(), please.size(), 0);
    int n = recv(playerfd, buf, sizeof(buf), 0);
    return string(buf, n);
}
int PLAYER::list_room(){
    int return_val = 1;
    string result = request("list_room");
    cout << "--------------------------------------------------\n";
    cout << result;
    cout << "--------------------------------------------------\n\n";
    if (result[12] == 'N') return_val = 0;
    return return_val;
}
void PLAYER::create_room(string room_name, string game_type, string room_type, string room_port){
    string message = "create_room "+room_name+" "+game_type+" "+room_type + " " + room_port;
    request(message);
    return;
}
void PLAYER::game_server(int gameClient_fd, sockaddr_in clientAddr, string game_type){
    string invitedMan = request("notyify_startGame");
    request("player_startGame");
    request("room_startGame");
    if (invitedMan == "") 
        cout << "One player join this room. Let's start playing." << endl;
    else
        cout << invitedMan << " has already joined this room. Let's start playing." << endl;
    string command = "g++ gameFolder/" + game_type + ".cpp -o game";
    system(command.c_str());
    command = "./game " + game_type + " " + to_string(gameClient_fd) + " " + invitedMan + " server";
    system(command.c_str());
    command = "rm game";
    system(command.c_str());
    cout << "Game end. Back to lobby.\n";
}
void PLAYER::game_client(string port_and_name){
    int gameClient_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (gameClient_fd < 0){
        cout << "Create socket error.\n";
        return;
    }
    stringstream ff(port_and_name);
    string port, name, type;
    ff >> port >> name >> type;
    cout << "Downloading newest version..." << endl;
    download_game(type);
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(stoi(port));
    inet_pton(AF_INET, "140.113.235.151", &serverAddr.sin_addr);
    sleep(1);
    //cout << port << endl;
    if (connect(gameClient_fd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        cerr << "Connect error" << endl;
        return;
    }
    request("change_status in_room");
    cout << "Waiting until room owner start the game." << endl;
    char buf[1024] = {0};
    int i = recv(playerfd, buf, sizeof(buf), 0);
    string str = string(buf);
    if (str[0]=='s'){
        request("player_startGame");
        cout << "You are in game now.\n";
        string command = "g++ gameFolder/" + type + ".cpp -o game";
        system(command.c_str());
        command = "./game " + type + " " + to_string(gameClient_fd) + " " + name + " client";
        system(command.c_str());
        command = "rm game";
        system(command.c_str());
        cout << "Game end. Back to lobby.\n";
    }else if (str[0]=='c'){
        stringstream ff(str);
        string room_name, game_type, room_type;
        ff >> room_name >> room_name >> game_type >> room_type;
        close(gameClient_fd);
        cout << "The original owner leave the room, you are the room owner now." << endl;
        cout << room_name << " " << game_type << " " << room_type << endl;
        int i = 1;
        while(i){
            i = in_room(room_name, game_type, room_type);
        }
        request("close_room");
        request("end_game");
    }
    
}
PLAYER::PLAYER(){
    playerfd = socket(AF_INET, SOCK_STREAM, 0);
    if (playerfd < 0){
        cout << "Create socket error.\n";
        exit(1);
    }
    serverSocket.sin_addr.s_addr = INADDR_ANY;
    serverSocket.sin_family = AF_INET;
    serverSocket.sin_port = htons(server_port);
    if (connect(playerfd, (sockaddr*)&serverSocket, sizeof(serverSocket)) < 0){
        cout << "Connection failed.\n";
        exit(1);
    }
    recv_message = false;
}
void PLAYER::log_in(){
    cout << "Welcom to Lobby Server.\n";
    string text = "Please enter an option.\n1. Register\n2. Login\n3. Exit\nI choose: ";
    while(true){
        string num;
        cout << text;
        while(cin >> num){
            if (num == "1" || num == "2" || num == "3"){
                break;
            }else{
                cout << "Wrong option. Type again.\n" << text << endl;
            }
        }
        string username, password;
        if (num=="1"){ //register
            cout << "Registing...\n";
            cout << "Username: ";
            cin >> username;
            cout << "Password: ";
            cin >> password;
            string message = "register " + username + " " + password;
            cout << request(message) << endl;
            sleep(1);
        }else if (num=="2"){ // login
            while(true){
                cout << "Login...\n";
                cout << "Username: ";
                cin >> username;
                cout << "Password: ";
                cin >> password;
                string message = "login " + username + " " + password;
                string reply = request(message);
                cout << reply << endl;
                if (reply == "Log in succeeded! Welcome to lobby."){
                    Username = username;
                    return;
                }else if (reply == "Incorrect password."){
                    // do nothing
                }else if (reply == "Account does not exist. Registe first."){
                    break;
                }else if (reply[0] == 'D'){
                    break;
                }
            }
            sleep(1);
        }else if (num == "3"){
            cout << "Leaving...\n";
            sleep(1);
            exit(0);
        }
    }
}
void PLAYER::display_online_status(){
    sleep(1);
    cout << "--------------------------------------------------\n";
    cout << request("status");
    cout << "--------------------------------------------------\n\n";
}
int PLAYER::select_option(){
    request("change_status Idle");
    display_online_status();
    recv_message = false;
    thread invitation_thread(&PLAYER::wait_for_invitation, this);
    // New part
    string chat;
    cout << "Welcom to lobby chat room." << endl;
    cout << "Chat with others or type \"quit\" to exit the room: ";
    cin.ignore();
    while(getline(cin, chat)){
        if (chat != "quit"){
            cout << "\033[F\033[2K" << "You: " << chat << endl;
            string please = "chat " + chat;
            send(playerfd, please.c_str(), please.size(), 0);
            cout << "Chat with others or type \"quit\" to exit the room: ";
        }else{
            string please = "terminate";
            send(playerfd, please.c_str(), please.size(), 0);
            invitation_thread.join();
            break;
        }
    }
    // New part
    request("change_status busy");
    cout << "Please select an option:\n";
    cout << "1. Logout\n";
    cout << "2. List rooms\n";
    cout << "3. Create room\n";
    cout << "4. Join room\n";
    // Add part
    cout << "5. List players\n";
    cout << "6. Invitation Management\n";
    cout << "7. List all game from server\n";
    cout << "8. Game Develop Management" << endl;
    cout << "9. Back to lobby chat room\nI choose: ";
    // Add part
    string choice, str = "123456789";
    while(cin >> choice){
        if (choice.size()!=1 || str.find(choice)==string::npos){
            cout << "Invalid input. Type again." << endl;
        }else break;
    }
    recv_message = false;
    if (choice == "1"){
        cout << "Logout...\n";
        request("logout");
        sleep(1);
        return 1;
    }else if (choice ==  "2"){
        list_room();
    }else if (choice == "3"){
        string game_type, room_type, room_name;
        cout << "Name your room.\nName: ";
        cin >> room_name;
        vector<string>games = list_game_from_server();
        cout << "Room for which game? Type its name or \"exit\" to exit" << endl;
        games.emplace_back("exit");
        while(cin >> game_type){
            auto it = find(games.begin(), games.end(), game_type);
            if (it == games.end()){
                cout << "No this game. Type again.\nI choose: ";
            }else break;
        }
        if (game_type == "exit"){
            cout << "Back to chat room.\n";
            return 0;
        }
        cout << "Downloading newest version..." << endl;
        download_game(game_type);
        cout << "Select room type.(1 or 2)\n1. public\n2. private\n";
        while(cin >> room_type){
            if (room_type == "1"){
                room_type = "yes";
                break;
            }else if (room_type == "2"){
                room_type = "no";
                break;
            }
            cout << "Invalid input. Type again.\n";
        }
        int i = 1;
        while(i){
            i = in_room(room_name, game_type, room_type);
        }
        request("close_room");
        request("end_game");
    }else if (choice == "4"){
        int r = list_room();
        if (r!=0){ // there are rooms
            cout << "You want to join which room ? Type its room name.\n";
            string room_name;
            cin >> room_name;
            string message = "join " + room_name;
            string ip_port= request(message); // form: ip/port
            if (ip_port[0]=='T') cout << ip_port << endl;
            else game_client(ip_port);
        }
        request("end_game");
    }else if (choice == "5"){
        // list player
        string please = "list_player";
        cout << "--------------------------------------------------\n";
        cout << request(please);
        cout << "--------------------------------------------------\n\n";
    }else if (choice == "6"){
        if (invitation_list.size()==0) {
            cout << "You did not receive any invitation." << endl;
            return 0;
        }
        cout << "Here are the invitations you received.\n";
        cout << "--------------------------------------------------" << endl;
        for (int i=0;i<invitation_list.size();i++){
            cout << i+1 << ": " << invitation_list[i] << endl;
        }
        cout << "--------------------------------------------------" << endl;
        cout << "Which one to answer? (Type the number)\nI choose: ";
        string answer;
        while(cin>>answer){
            try {
                int i = stoi(answer);
                if (i<=0 || i>invitation_list.size()){
                    cout << "No this choice.\nI choose: ";
                }else break;
            }catch(...){
                cout << "No this choice.\nI choose: ";
            }
        }
        int i = stoi(answer)-1;
        string text = invitation_list[i];
        invitation_list.erase(invitation_list.begin()+i);
        string inviteMan = text.substr(25);
        inviteMan.resize(inviteMan.size() - 16);
        cout << "Your reply is (yes/no): ";
        string reply;
        while (cin >> reply){
            if (reply!="yes" && reply!="no"){
                cout << "No this option. Type again.\nYour reply is(yes/no): ";
            }else break;
        }
        string please = "reply_invitation " + inviteMan + " " + reply;
        string req_reply = request(please);
        cout << req_reply << endl;
        if (req_reply[0] == 'Y' && reply == "yes"){
            please = "join_invitation " + inviteMan;
            game_client(request(please));
        }
    }else if (choice == "8"){
        while (true){
            cout << "Enter game develop management" << endl;
            cout << "1. List your game" << endl;
            cout << "2. Publish the game" << endl;
            cout << "3. Back to lobby" << endl;
            cout << "4. Modify your game" << endl;
            cout << "I choose: ";
            string choice_8;
            while(cin >> choice_8){
                if (choice_8!="1" && choice_8!="2" && choice_8!="3" && choice_8!="4"){
                    cout << "No this option. Type again.\nI choose: ";
                }else break;
            }
            if (choice_8 == "1") list_my_game();
            else if (choice_8 =="3") break;
            else if (choice_8 == "4"){
                vector<string>games = list_my_game();
                games.emplace_back("exit");
                cout << "You want to modify which game? Type its name or type exit to back.\nI choose: ";
                string game;
                while(cin >> game){
                    auto it = find(games.begin(), games.end(), game);
                    if (it == games.end()){
                         cout << "No this game. Type again.\nI choose: ";
                    }else break;
                }
                if (game == "exit") continue;
                string command = "vim gameFolder/" + game + ".cpp";
                system(command.c_str());
                cout << "Description for this game version?" << endl;
                string desc;
                cin.ignore();
                getline(cin, desc);
                modify_csv(game, desc);
            }else if (choice_8 == "2"){
                vector<string>games = list_my_game();
                games.emplace_back("exit");
                cout << "You want to publish which game? Type its name or type exit to back.\nI choose: ";
                string game;
                while(cin >> game){
                    auto it = find(games.begin(), games.end(), game);
                    if (it == games.end()){
                         cout << "No this game. Type again.\nI choose: ";
                    }else break;
                }
                if (game == "exit") continue;
                upload_game(game);
            }
        }
    }else if (choice == "7"){
        vector<string>games = list_game_from_server();
        string answer;
        cout << "Want to download game? (yes/no): ";
        while (cin >> answer){
            if (answer!="yes" && answer!="no"){
                cout << "No this option. Type again (yes/np): ";
            }else break;
        }
        games.emplace_back("exit");
        if (answer == "yes"){
            cout << "Which game to download? Type its name or exit to exit" << endl;
            while(cin >> answer){
                auto it = find(games.begin(), games.end(), answer);
                if (it == games.end()){
                    cout << "No this game. Type again.\nI choose: ";
                }else break;
            }
            if (answer != "exit"){
                download_game(answer);
            }
        }
    }
    cout << "Back to chat room.\n";
    return 0;
}
void PLAYER::download_game(string name){
    cout << "Downloading..." << endl;
    ofstream file("gameFolder/" + name + ".cpp");
    string please = "download 0 " + name; 
    cout << "[>" << flush;
    while(true){
        string reply = request(please);
        int blank = reply.find(" ");
        int count = stoi(reply.substr(0, blank));
        string line = reply.substr(blank+1);
        file << line;
        if (count != -1){
            please = "download " + to_string(count+1) + " " + name;
        }else break;
        cout << "\b=>" << flush;
    }
    cout <<"\b=]" << endl;
    file.close();
    modify_csv(name, request("descript " + name));
    cout << "finish" << endl;
    sleep(1);
}
void PLAYER::modify_csv(string game, string descript){
    string gamePath = "gameFolder/descript.csv";
    ifstream file(gamePath);
    stringstream buffer;
    string line;
    int i = 0;
    while(getline(file, line)){
        int firstComma = line.find(",");
        if (line.substr(0, firstComma) == game){
            int secComma = line.find(",", firstComma+1);
            line = line.substr(0, secComma);

            firstComma = descript.find(",");
            if (descript.substr(0, firstComma) == game){
                secComma = descript.find(",", firstComma+1);
                descript = descript.substr(secComma+1);
            }

            line += "," + descript;
            i = 1;
        }
        buffer << line << "\n";
    }
    if (i==0) buffer << descript << "\n";
    file.close();
    ofstream ofile(gamePath, ios::trunc);
    ofile << buffer.str();
    ofile.close();
}
void PLAYER::upload_game(string game){
    ifstream csvFile("gameFolder/descript.csv");
    string line;
    while(getline(csvFile, line)){
        int firstComma = line.find(",");
        if (line.substr(0, firstComma)==game){
            request("modify_csv " + line);
            break;
        }
    }
    csvFile.close();
    string gameName = "gameFolder/" + game + ".cpp";
    ifstream file(gameName);
    line = "";
    int i = 0;
    cout << "[>" << flush;
    while(getline(file, line)){
        line += "\n";
        string please = (i==0)? "overwr" : "append";
        please = "upload " + please + " " + game+ " " + line;
        request(please);
        i++;
        cout << "\b=>" << flush;
        sleep(0.7);
    }
    cout << "\b=]" << endl;
    cout << "Upload file finish" << endl;
    sleep(1);
}
vector<string> PLAYER::list_my_game(){
    ifstream csvFile("gameFolder/descript.csv");
    vector<string>result;
    string content;
    getline(csvFile, content);
    cout << left;
    cout << setw(15) << "Game Name"
            << setw(15) << "Developer"
            << setw(15) << "Introduction" << endl;
    cout << "---------------------------------------------" << endl;
    while(getline(csvFile, content)){
        int firstComma = content.find(",");
        int secComma = content.find(",", firstComma+1);
        cout << left;
        cout << setw(15) << content.substr(0, firstComma)
                << setw(15) << content.substr(firstComma+1, secComma-firstComma-1)
                << setw(15) << content.substr(secComma+1) << endl;
        result.emplace_back(content.substr(0, firstComma));
    }
    csvFile.close();
    return result;
}
vector<string> PLAYER::list_game_from_server(){
    string please = "list_game";
    string reply = request(please);
    vector<string>games;
    int next_line = reply.find("\n"), i = 0;
    while(next_line != string::npos){
        string content = reply.substr(0, next_line);
        int firstComma = content.find(",");
        int secComma = content.find(",", firstComma+1);
        cout << left;
        cout << setw(15) << content.substr(0, firstComma)
                << setw(15) << content.substr(firstComma+1, secComma-firstComma-1)
                << setw(15) << content.substr(secComma+1) << endl;
        if (i==0){
            cout << "---------------------------------------------" << endl;
            i++;
        }
        games.emplace_back(content.substr(0, firstComma));
        reply = reply.substr(next_line+1);
        next_line = reply.find("\n");
    }
    return games;
}