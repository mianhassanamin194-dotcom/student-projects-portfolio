#include <iostream>
using namespace std;
void display(char *b){
	//It takes pointer array of box as input and display the game layout
	cout<<"["<<b[0]<<"]______";
	cout<<"["<<b[1]<<"]______";
	cout<<"["<<b[2]<<"]  \n";
	cout<<" |\\       |       /|  \n";
	cout<<" |  \\     |     /  |  \n";
	cout<<" |    \\   |   /    |  \n";
	cout<<" |      \\ | /      |  \n";
	cout<<"["<<b[3]<<"]______";
	cout<<"["<<b[4]<<"]______";
	cout<<"["<<b[5]<<"]  \n";
	cout<<" |      / | \\      |  \n";
	cout<<" |    /   |   \\    |  \n";
	cout<<" |  /     |     \\  |  \n";
	cout<<" |/       |       \\|  \n";
	cout<<"["<<b[6]<<"]______";
	cout<<"["<<b[7]<<"]______";
	cout<<"["<<b[8]<<"]  \n";
}
bool isWin(char *b,char &player){
	/*It takes pointer array of box as input and player character
	and checks if any player has won and display Win & Congratulation message
	otherwise switches the player alternatingly
	*/
	bool win = 0;
	bool r1 = ((b[0]==b[1])&&(b[1]==b[2]));
	bool r2 = ((b[3]==b[4])&&(b[4]==b[5]));
	bool r3 = ((b[6]==b[7])&&(b[7]==b[8]));

	bool c1 = ((b[0]==b[3])&&(b[3]==b[6]));
	bool c2 = ((b[1]==b[4])&&(b[4]==b[7]));
	bool c3 = ((b[2]==b[5])&&(b[5]==b[8]));

	bool d1 = ((b[0]==b[4])&&(b[4]==b[8]));
	bool d2 = ((b[2]==b[4])&&(b[4]==b[6]));

	bool row = ((r1||r2)||(r2||r3));
	bool col = ((c1||c2)||(c2||c3));
	bool dia = (d1||d2);

	if((row||col)||(row||dia)){
		cout<<"Win\n";
		win = 1;
	}

	if(win == 1){
		cout<<"Congratulation["<<player<<"]!........ \n";
		return 1;
		}
	if(player == 'A'){	player = 'B';}
	else if(player == 'B'){	player = 'A';}
	return 0;
}
bool input(char *b, char player, int InTarget, int InShift){
	bool win = 0;//For termination condition
	for(int i=1;i<=6;i++){
		// It runs for only first 6th iterations
		target1:
		cout<<"\nTarget Box["<<player<<"]:";
		cin>>InTarget;
		if((InTarget > 8)||(InTarget < 0)){
			system("cls");
			cout<<endl;display(b);
			cout<<"Out of range target is not allowed.\n";
			cout<<"Try Again!.....\n";
			goto target1;
		}
		else if(( b[InTarget] == 'B')||( b[InTarget] == 'A')){
			system("cls");
			cout<<endl;display(b);
			cout<<"Box is already filled!\n";
			cout<<"Try Again!.....\n";
			goto target1;
		}
		else{
			b[InTarget] = player;//It assigns Character corresponding to Player to the Input targeted box
		}

		system("cls");
		cout<<endl;display(b);
		win = isWin(b,player);
		if (win == 1){return 0;}// If win is true it will terminate the program
	}

	while(1){
		//It runs infinitely untill Win is not satisfied
		shift:
		cout<<"\nShift Box["<<player<<"]:";cin>>InShift;
		if((InShift > 8)||(InShift < 0)){
			// It checks if shift box number is out of range
			target2:
				system("cls");
				cout<<endl;display(b);
				cout<<"Out of range shift is not allowed.\n";
				cout<<"Try Again!.....\n";
				goto shift;
		}
		else if (b[InShift] != player){
				system("cls");
				cout<<endl;display(b);
				cout<<"Select box["<<player<<"] to shift.\n";
				cout<<"Try Again!.....\n";
				goto shift;
		}
		cout<<"Target Box["<<player<<"]:";cin>>InTarget;

			if((InTarget > 8)||(InTarget < 0)){
				system("cls");
				cout<<endl;display(b);
				cout<<"Out of range target is not allowed.\n";
				cout<<"Try Again!.....\n";
				goto shift;
			}
			else if(( b[InTarget] == 'B')||( b[InTarget] == 'A')){
				system("cls");
				cout<<endl;display(b);
				cout<<"Box is already filled!\n";
				cout<<"Try Again!.....\n";
				goto shift;
			}
			else if(b[InShift] == player){
				//It replace Shifted box with its origional number after shift to targeted box
				if((InShift==0)&&((InTarget==1)||(InTarget==3)||(InTarget==4))){
					b[InShift]='0';}
				else if((InShift==1)&&((InTarget==0)||(InTarget==2)||(InTarget==4))){
					b[InShift]='1';}
				else if((InShift==2)&&((InTarget==1)||(InTarget==5)||(InTarget==4))){
					b[InShift]='2';}
				else if((InShift==3)&&((InTarget==0)||(InTarget==6)||(InTarget==4))){
					b[InShift]='3';}
				else if(InShift==4){
					b[InShift]='4';}
				else if((InShift==5)&&((InTarget==2)||(InTarget==8)||(InTarget==4))){
					b[InShift]='5';}
				else if((InShift==6)&&((InTarget==3)||(InTarget==7)||(InTarget==4))){
					b[InShift]='6';}
				else if((InShift==7)&&((InTarget==6)||(InTarget==8)||(InTarget==4))){
					b[InShift]='7';}
				else if((InShift==8)&&((InTarget==7)||(InTarget==5)||(InTarget==4))){
					b[InShift]='8';}
				else{
					goto target2;}
				//It assigns Character corresponding to Player to the Input targeted box
				b[InTarget] = player;
			}

			system("cls");
			cout<<endl;display(b);
			win = isWin(b,player);
			if (win == 1){return 0;}// If win is true it will terminate the program
	}
}
int main(){
	char b[]={'0','1','2','3','4','5','6','7','8'};// For box

	int InShift, InTarget;// For inputs
	char player = 'A';// For switching Player
	system("cls");//For clear screen
	cout<<endl;display(b);
	input(b,player,InTarget,InShift);
}