#include <stdio.h>
#include <stdlib.h>
#include <time.h>

const int ship[5] = {5, 4, 3, 3, 2};

int setSeed(int inputSeed){
    if (inputSeed == 0){
        inputSeed = time(NULL);
    }
    srand(inputSeed);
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
// 2 => status of the part, 0 for null, 1 for sunk, 2 for good

int CanPlace(int x, int y, int dir, int ship){
    // XY coords and dir for orientation
    // checking direction wise
    if (dir == 0){
        //from the given coordinate check upwards
        //  X coordinate is irrelevant
        if (y < ship){
            return -1;
        }        
    }
    if (dir == 1){
        //from the given coordinate check Downwards
        //  X coordinate is irrelevant
        if (10 - y < ship){
            return -1;
        }        
    }
    if (dir == 2){
        //from the given coordinate check Right (east)
        //  y coordinate is irrelevant
        if (10 - x < ship){
            return -1;
        }        
    }
    if (dir == 3){
        //from the given coordinate check Westward left
        //  y coordinate is irrelevant
        if (x < ship){
            return -1;
        }        
    }
    // all errors taken care of
    return 0;
}

int PlaceFunc(int x, int y, int dir, int ship){
    if (CanPlace(x, y, dir, ship == -1)) {
        // invalid coords
    }
    else{

    }

}

int computerInit(){
    //setting the board for the computer;
    int orientation;
    // placing ships for the computer in the same order but randomized
    for (int i = 0; i<10;i++){
        orientation = 0;
        orientation = rand() % 4;
        // this ggives 0,1,2,3. we assign these as NSEW
        //placing logic
    }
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

int PlayerInit(){
    // Board design, 10x10 board with 3 properties, what is present, section details and current status
    int board[10][10][3];
    // filling the board with water    
    for (int i = 0; i < 10; i++){
        for (int j = 0; j < 10; j++){
            for(int k = 0; k < 3; k++){
                board[i][j][k] = 0; // 0 for water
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

}
