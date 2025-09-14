#include <sys/socket.h>
#include <arpa/inet.h>
#include<bits/stdc++.h>
// demo1209
using namespace std;
class GAME{
private:
private:
    int **board; // 1 for your piece, -1 for opponents, 0 for empty
    int rows, cols, sockfd;
    string game_name, opponent;
    bool check(int row, int col);
    void print_board();
    pair<int,int>user_input();
    void error_msg();
    tuple<int,int,int> get_opponent_info();
public:
    GAME(string game_name, int sockfd, string opponent);
    void play_server();
    void play_client();
};
void GAME::error_msg(){
    cout << "Invalid input." << endl;
    sleep(1);
}
pair<int,int> GAME::user_input(){
    int row, col;
    while(true){
        cout << "Your turn. Where would you like to place your piece? Or type \"exit\" to leave the game\n";
        string input;
        cout << "Row(1 to " << rows << "): ";
        cin >> input;
        int number;
        try{
            number = stoi(input);
        }catch(...){
            if (input=="exit") return {-1,-1};
            error_msg();
            continue;
        }
        if (!(1<=number && number<=rows)){
            error_msg();
            continue;
        }
        row = number-1;
        cout << "Col(A to " << char('A'-1+cols) << "): ";
        cin >> input;
        if (input.size()!=1 || !('A'<=input[0] && input[0]<='A'-1+cols)){
            if (input=="exit") return {-1,-1};
            error_msg();
            continue;
        }
        col = input[0]-'A';
        if (game_name == "Gomoku"){
            if (board[row][col]==0) break;
            else cout << "Sorry, this place had been taken.\n";
        }else{
            if (board[row][col]!=0){
                cout << "Sorry, this place has been taken.\n";
            }else if(row+1<rows && board[row+1][col]==0){
                cout << "Sorrt, this place is invalid.\n";
            }else break;
        }
        
    }
    return {row, col};
}
GAME::GAME(string game_name, int sockfd, string opponent):sockfd(sockfd),opponent(opponent){
    this->game_name = game_name;
    if (game_name == "Gomoku"){
        rows = 15;
        cols = 15;
    }else{
        rows = 6;
        cols = 7;
    }
    board = new int*[rows];
    for (int i=0;i<rows;i++){
        board[i] = new int[cols];
        for (int j=0;j<cols;j++){
            board[i][j] = 0;
        }
    }
    
}

void GAME::print_board(){
    cout << "   ";
    for (int i=0;i<cols;i++){
        cout << char('A'+i) << " ";
    }
    cout << endl;
    for (int i=0;i<rows;i++){
        cout << i+1;
        if (i<9) cout << " ";
        //else cout << " ";
        for (int j=0;j<cols;j++){
            if (board[i][j]!=0)
                if (board[i][j]==1)
                    cout << " O";
                else
                    cout << " X";
            else
                cout << " *";
        }
        cout << endl;
    }
}
tuple<int,int,int> GAME::get_opponent_info(){
    char buf[1024] = {0};
    int n = recv(sockfd, buf, sizeof(buf), 0);
    buf[n] = '\0';
    stringstream ff;
    ff << string(buf);
    int row, col, win;
    ff >> row >> col >> win;
    return {row, col, win};
} 
void GAME::play_server(){
    cout << "Starting " << game_name << "..." << endl;
    cout << "Your pieces are represented by 'O'." << endl;
    print_board();
    while(true){
        pair<int,int>position = user_input();
        int row = position.first, col = position.second;
        int WinOrLose;
        if (!(row==-1 && col == -1)){
            WinOrLose = check(row, col);
            print_board();
        }else WinOrLose = -2;
        
        string message = to_string(row) + " " + to_string(col) + " " + to_string(WinOrLose);
        send(sockfd, message.c_str(), message.size(), 0);
        if (WinOrLose==-2){
            cout << "You lose! QQ\n";
            break;
        }else if(WinOrLose){
            cout << "You win! Congratulation!\n";
            break;
        }else{ 
            cout << "Waiting for " << opponent << " to place his piece." << endl;
            tuple<int,int,int>opponent_info = get_opponent_info();
            if (get<2>(opponent_info) == -2){
                cout << "He quit, you win! Congratulation!\n";
                break;
            }
            board[get<0>(opponent_info)][get<1>(opponent_info)] = -1;
            if (get<2>(opponent_info) == 1){
                cout << "You Lose! QQ\n";
                break;
            }
            print_board();
        }
    }
}
void GAME::play_client(){
    cout << "Starting " << game_name << "..." << endl;
    cout << "Your pieces are represented by 'O'." << endl;
    print_board();
    cout << "Waiting for " << opponent << " to place his piece." << endl;
    while(true){
        tuple<int,int,int>opponent_info = get_opponent_info();
        if (get<2>(opponent_info) == -2){
            cout << "He quit, you win! Congratulation!\n";
            break;
        }
        board[get<0>(opponent_info)][get<1>(opponent_info)] = -1;
        if (get<2>(opponent_info) == 1){
            cout << "You Lose! QQ\n";
            break;
        }
        print_board();
        pair<int,int>position = user_input();
        int row = position.first, col = position.second, WinOrLose = -2;
        if (!(row==-1 && col == -1)){
            WinOrLose = check(row, col);
            print_board();
        }
        string message = to_string(row) + " " + to_string(col) + " " + to_string(WinOrLose);
        send(sockfd, message.c_str(), message.size(), 0);
        if (WinOrLose==-2){
            cout << "You lose! QQ\n";
            break;
        }else if (WinOrLose){
            cout << "You win! Congratulation!\n";
            break;
        }else cout << "Waiting for " << opponent << " to place his piece." << endl;
    }
}
bool GAME::check(int row, int col){
    int h=1, v=1, r=1, l=1, win;
    if (game_name == "Gomoku") win = 5;
    else win = 4;
    board[row][col] = 1;
    for (int i=row-1;i>=0;i--){
        if (board[i][col]>0) v++;
        else break;
    }
    for (int i=row+1;i<rows;i++){
        if (board[i][col]>0) v++;
        else break;
    }
    for (int i=col-1;i>=0;i--){
        if (board[row][i]>0) h++;
        else break;
    }
    for (int i=col+1;i<cols;i++){
        if (board[row][i]>0) h++;
        else break;
    }
    for (int i=1;row-i>=0 && col-i>=0 ;i++){
        if (board[row-i][col-i]>0) l++;
        else break;
    }
    for (int i=1;row+i<rows && col+i<cols;i++){
        if (board[row+i][col+i]>0) l++;
        else break;
    }
    for (int i=1;row-i>=0 && col+i<cols ;i++){
        if (board[row-i][col+i]>0) r++;
        else break;
    }
    for (int i=1;row+i<rows && col-i>=0;i++){
        if (board[row+i][col-i]>0) r++;
        else break;
    }
    return (h>=win || v>=win || r>=win || l>=win);
}
int main(int argc, char* argv[]){
    string type = string(argv[1]);
    int fd = stoi(string(argv[2]));
    string name = string(argv[3]);
    GAME me(type, fd, name);
    if (string(argv[4])=="server"){
        me.play_server();
    }else me.play_client();
    return 0;
}



