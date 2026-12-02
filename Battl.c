#include <stdio.h>
#include <stdlib.h>
#include <time.h>

const int shipLength[5] = {5, 4, 3, 3, 2};
const int shipID[5] = {1, 2, 3, 4, 5};

int main(){
    printf("Compiled");
    // replace with required function calls and appropriate flow
}

int setSeed(int inputSeed){
    if (inputSeed == 0){
        inputSeed = time(NULL);
    }
    srand(inputSeed);
    // the seed is entered by the user in th UI
}
//call seed from the entered seed from js

int html(){
    FILE *file = fopen("index.html", "w");
    if (file == NULL){
        printf("Failed to create file");
    }
    fputs("<!DOCTYPE HTML>\n", file);
}

int css(){

}

int js(){
    
}

// IDs of boards
// for each cell, 0 => ship ID (0 to 5)
// 1 => Ship Section assuming ship exists aka 0 is 0 water
// 2 => status of the part, 0 for untouched, 1 for hit, 2 for miss

int CanPlace(int x, int y, int dir, int shipLength, int board[10][10][3]){
    // XY coords and dir for orientation
    // checking direction wise
    if (dir == 0){
        //from the given coordinate check upwards
        //  y coordinate is irrelevant
        if (x < shipLength - 1){
            return -1;
        }        
    }
    if (dir == 1){
        //from the given coordinate check Downwards
        //  y coordinate is irrelevant
        if (10 - x < shipLength){
            return -1;
        }        
    }
    if (dir == 2){
        //from the given coordinate check west (left)
        //  x coordinate is irrelevant
        if (y < shipLength -1){
            return -1;
        }        
    }
    if (dir == 3){
        //from the given coordinate check eastright
        //  x coordinate is irrelevant
        if (10 - y < shipLength){
            return -1;
        }        
    }
    // overlap protection
    if (board[x][y][0] != 0){
        return -1;
    }
    // all errors taken care of
    return 0;
}

int PlaceFunc(int x, int y, int dir, int shipLength, int board[10][10][3], int shipID, int fillStats[10][10][1]){
    if (CanPlace(x, y, dir, shipLength, board) == -1) {
        // invalid coords
        return -1;
    }
    else{
       if (dir == 0){
            int section_count = 1;
            for (int i = 0; i < shipLength; i++){
                board[x-i][y][0] = shipID;
                board[x-i][y][1] = section_count;
                board[x-i][y][2] = 0;
                fillStats[x-i][y][1] = 1;
                section_count++;
        }        
    }
    if (dir == 1){
            int section_count = 1;
            for (int j = 0; j <shipLength; j++){
                board[x+j][y][0] = shipID;
                board[x+j][y][1] = section_count;
                board[x+j][y][2] = 0;
                fillStats[x+j][y][1] = 1;
                section_count++;
        }        
    }
    if (dir == 2){
            int section_count = 1;
            for (int k = 0; k < shipLength; k++){
                board[x][y-k][0] = shipID;
                board[x][y-k][1] = section_count;
                board[x][y-k][2] = 0;
                fillStats[x][y-k][1] = 1;
                section_count++;
        }        
    }
    if (dir == 3){
        int section_count = 1;
            for (int l = 0; l < shipLength; l++){
                board[x][y+l][0] = shipID;
                board[x][y+l][1] = section_count;
                board[x][y+l][2] = 0;
                fillStats[x][y+l][1] = 1;
                section_count++;     
            } 
    }
    // logic being that this function ensures the user to be canonical, the computer however will never need to be corrected as it
    //accounts for that while placing
    }
}

int computerInit(){
    int computerBoard[10][10][3]; 
    // prefilling with water cuz c is fast and i dont care
    for (int i = 0; i < 10; i++){
        for (int j = 0; j < 10; j++){
            for(int k = 0; k < 3; k++){
                computerBoard[i][j][k] = 0; // 0 for water
            }

        }
    }
}

int computerPlace(int cBoard[10][10][3], int ShipID[5], int ShipLen[5]){
    //Placing the boats
    //setting the board for the computer;
    int orientation;
    int fillStats[10][10][1];
    // placing ships for the computer in the same order but randomized

    for (int i = 1; i<=5;i++){
        orientation = 0;
        orientation = rand() % 4; // feel free to change this logic to make it seeded as in the same board pattern is gotten with the same seed
        // this ggives 0,1,2,3. we assign these as NSEW
        //placing logic
        // Here the computer places a boat randomly based on the seed and then from there it finds the largest rectangular area that is free in the grid
        // places the boat there and repeat for all the boats, feel free to tweak this to make more sense
        

    }
}

int PlayerInit(){
    // Board design, 10x10 board with 3 properties, what is present, section details and current status
    int playerBoard[10][10][3];
    // filling the board with water    
    for (int i = 0; i < 10; i++){
        for (int j = 0; j < 10; j++){
            for(int k = 0; k < 3; k++){
                playerBoard[i][j][k] = 0; // 0 for water
            }

        }
    }
    /*
    Aircraft carriers == 5; code 1
    Battleship == 4; code 2
    Cruiser == 3; code 3
    Submarine == 3; code 4
    Destroyer == 2; code 5
    */

    int computerAI(){
        // the core logic is the best battleship strat, i.e go hitting ever other tile starting from the most open tile, use like a heat map or something as needed
        // make the chance that it chooses the best spot dependent on the difficulty chosen by the user in UI
    }
    
}

