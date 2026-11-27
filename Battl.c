#include <stdio.h>
#include <stdlib.h>

int html(){
    FILE *file = fopen("index.html", "w");
    if (file != NULL){
        printf("Failed to create file");
    }
    

}

int css(){

}

int js(){
    
}

int computer(){
    
}

int PlayerInit(){
    // Board design, 10x10 board with 3 properties, what is present, section details and current status
    int board[10][10][2];
    // filling the board with water    
    for (int i = 0; i < 10; i++){
        for (int j = 0; i < 10; j++){
            for(int k = 0; i < 2; k++){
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
