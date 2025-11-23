#include <iostream>
#include<string>
#include <istream>
#include <fstream>

#include "lex.h"
#include "parser.h"
using namespace std;

namespace Parser {
	bool pushed_back = false;
	LexItem	pushed_token;

	static LexItem GetNextToken(istream& in, int& line) {
		if (pushed_back) {
			pushed_back = false;
			return pushed_token;
		}
		return getNextToken(in, line);
	}

	static void PushBackToken(LexItem& t) {
		if (pushed_back) {
			abort();
		}
		pushed_back = true;
		pushed_token = t;
	}
}

static int error_count = 0;

int ErrCount()
{
	return error_count;
}

void ParseError(int line, string msg)
{
	++error_count;
	cout << line << ": " << msg << endl;
}

bool IdentList(istream& in, int& line);

//PrintStmt:= PRINT *, ExpreList 
bool PrintStmt(istream& in, int& line) {
	LexItem t;

	t = Parser::GetNextToken(in, line);

	if (t != DEF) {

		ParseError(line, "Print statement syntax error.");
		return false;
	}
	t = Parser::GetNextToken(in, line);

	if (t != COMMA) {

		ParseError(line, "Missing Comma.");
		return false;
	}
	bool ex = ExprList(in, line);

	if (!ex) {
		ParseError(line, "Missing expression after Print Statement");
		return false;
	}
	return ex;
}//End of PrintStmt


//ExprList:= Expr {,Expr}
bool ExprList(istream& in, int& line) {
	bool status = false;

	status = Expr(in, line);
	if (!status) {
		ParseError(line, "Missing Expression");
		return false;
	}

	LexItem tok = Parser::GetNextToken(in, line);

	if (tok == COMMA) {
		status = ExprList(in, line);
	}
	else if (tok.GetToken() == ERR) {
		ParseError(line, "Unrecognized Input Pattern");
		cout << "(" << tok.GetLexeme() << ")" << endl;
		return false;
	}
	else {
		Parser::PushBackToken(tok);
		return true;
	}
	return status;
}//End of ExprList

//STARTING here; converting EBNF to BNF / creating a parser for SFort95 EBNF

//Prog ::= PROGRAM IDENT {Decl} {Stmt} END PROGRAM IDENT 
bool Prog(istream& in, int& line)
{
	//Check for mandatory PROGRAM Token
	LexItem nextToken = Parser::GetNextToken(in, line); //gets the next token 
	if (nextToken != PROGRAM) { //if next token ISN'T PROGRAM
		ParseError(line, "IN Prog Expected PROGRAM Token"); //print parse error
		return false;
	}

	//Check for IDENT Token
	LexItem nextToken = Parser::GetNextToken(in, line); //gets the next token 
	if (nextToken != IDENT) {
		ParseError(line, "IN Prog Expected IDENT Token");
		return false;
	}

	//runs Decl 0 or more times cuz { } = zero or more 
	//this isn't a token this is function, thats why your going to it and defining it
	while (true) {
		nextToken = Parser::GetNextToken(in, line); //gets the next token
		//checks if next token is not any type then leave Decl loop,else call Decl
		if (nextToken != INTEGER && nextToken != REAL && nextToken != CHARACTER) { //hehe I negated it, 241 :) 
			Parser::PushBackToken(nextToken); //Since next token is being checked have to put it back
			break;
			//if it IS int, real, character, then it will go to type function???
		}
		else {
			//Check to see if Decl is in the fuction line or not 
			if (!Decl(in, line)) {
				ParseError(line, "IN Prog Expected Decl To Work");
				return false;
			}
		}
	}

	//run Stmt 0 or more times, stop loop when encountering END Token
	while (true)
	{
		// why do u define decl with int real and char but not this function?
		nextToken = Parser::GetNextToken(in, line);
		if (nextToken == END) break; //stop when END occurs
		else
		{
			if (!Stmt(in, line))
			{
				ParseError(line, "IN Prog Expected Stmt To Work");
				return false;
			}
		}
	}

	//Check for END Token
	LexItem nextToken = Parser::GetNextToken(in, line); //gets the next token 
	if (nextToken != END) { //then sees if the token passes or not 
		ParseError(line, "IN Prog Expected END Token");
		return false;
	}

	//Check for PROGRAM Token
	LexItem nextToken = Parser::GetNextToken(in, line); //gets the next token 
	if (nextToken != PROGRAM) {
		ParseError(line, "IN Prog Expected PROGRAM Token");
		return false;
	}

	//Check for IDENT TOken
	LexItem nextToken = Parser::GetNextToken(in, line); //gets the next token 
	if (nextToken != IDENT) {
		ParseError(line, "IN Prog Expected IDENT Token");
		return false;
	}

	return true; //At end of evey function (prog), cuz if no errors occur then everything went well
}

//Decl ::= Type :: VarList
bool Decl(istream& in, int& line) {

	//Check that Type Function passes
	if (!Type(in, line)) {
		ParseError(line, "IN Decl Expected Type To Work");
		return false;
	}

	//Check for DCOLON Token ( :: )
	LexItem nextToken = Parser::GetNextToken(in, line); //gets the next token 
	if (nextToken != DCOLON) {
		ParseError(line, "IN Decl Expected DCOLON Token");
		return false;
	}

	//Check that VarList Function passes
	if (!VarList(in, line)) {
		ParseError(line, "IN Decl Expected VarList To Work");
		return false;
	}
	return true;
}

//Type ::= INTEGER | REAL | CHARARACTER [(LEN = ICONST)]
bool Type(istream& in, int& line) {

	//Check for either INTEGER or REAL or CHARACTER Token, ' == ' checks , ' = ' assigns
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken == INTEGER || nextToken == REAL || nextToken == CHARACTER) {
		//if CHARACTER Token,
		if (nextToken == CHARACTER) 
		{
			//Check for LPAREN Token   
			LexItem nextToken = Parser::GetNextToken(in, line);  
			if (nextToken != LPAREN) 
			{
				ParseError(line, "IN Type Expected LPAREN Token");
				//If no LPAREN after CHARACTER TOKEN return the token
				Parser::PushBackToken(nextToken); // or return nextToken? 
				break;
			}
			//then LEN Token 
			LexItem nextToken = Parser::GetNextToken(in, line); 
			if (nextToken != LEN) 
			{
				ParseError(line, "IN Type Expected LEN Token");
				return false;
			}
			//then ASSOP Token
			LexItem nextToken = Parser::GetNextToken(in, line); 
			if (nextToken != ASSOP)
			{
				ParseError(line, "IN Type Expected ASSOP Token");
				return false;
			}
			//then ICONST Token
			LexItem nextToken = Parser::GetNextToken(in, line); 
			if (nextToken != ICONST)
			{
				ParseError(line, "IN Type Expected ICONST Token");
				return false;
			}
			//then RPAREN Token
			LexItem nextToken = Parser::GetNextToken(in, line); 
			if (nextToken != RPAREN)
			{
				ParseError(line, "IN Type Expected RPAREN Token");
				return false;
			}
		}
	}
	return true;
}

//VarList ::= Var [= Expr] {, Var [= Expr]}
bool VarList(istream& in, int& line) {

	//Check that Var function passes
	if (!Var(in, line)) 
	{
		ParseError(line, "IN VarList Expected Var To Work");
		return false;
	}

	//Check for optional ASSOP, if none then pushback the token
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken == ASSOP) 
	{
		//Check that Expr function passes
		if (!Expr(in, line)) {
			ParseError(line, "IN VarList Expected Expr To Work");
			return false;
		}
	}
	else
	{
		Parser::PushBackToken(nextToken);
	}

	//while loop to check for {, Var [= Expr]}
	while (true) {
		//Check if there is COMMA Token, if not  push it back
		LexItem nextToken = Parser::GetNextToken(in, line);
		if (nextToken != COMMA) //negation :)))
		{
			Parser::PushBackToken(nextToken);
			break;
		}

		//Do as above and check Var function passes and optional ASSOP and Expr function
		if (!Var(in, line))
		{
			ParseError(line, "IN VarList Expected Var To Work");
			return false;
		}

		LexItem nextToken = Parser::GetNextToken(in, line);
		if (nextToken == ASSOP) // [= Expr]
		{
			if (!Expr(in, line)) {
				ParseError(line, "IN VarList Expected Expr To Work");
				return false;
			}
		}
		else
		{
			Parser::PushBackToken(nextToken);
		}
	}
	return true;
}

//Stmt ::= AssigStmt | BlockIfStmt | PrintStmt | SimpleIfStmt
bool Stmt(istream& in, int& line) //there might be an error
{
	//If the next Token is an IDENT push it back and check AssignStmt passes
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken == IDENT) { //identifer, push back to see if in assignmentStmt
		Parser::PushBackToken(nextToken); 
		if (!AssignStmt(in, line)) {
			ParseError(line, "IN Stmt Expected AssignStmt To Work");
			return false;
		}
	}

	//else if next token is IF 
	else if (nextToken == IF) //needs to see if its a part of ifstmt block
	{
		//Check for LPAREN Token
		LexItem nextToken = Parser::GetNextToken(in, line); 
		if (nextToken != LPAREN) {
			ParseError(line, "IN Stmt Expected LPAREN Token");
			return false;
		}
		//Check RelExpr function passes
		if (!RelExpr(in, line)) {
			ParseError(line, "IN Stmt Expected RelExpr To Work");
			return false;
		}
		//Check for RPAREN Token
		LexItem nextToken = Parser::GetNextToken(in, line);  
		if (nextToken != RPAREN) {
			ParseError(line, "IN Stmt Expected RPAREN Token");
			return false;
		}
		//Check for THEN Token
		LexItem nextToken = Parser::GetNextToken(in, line);
		if (nextToken != THEN) {
			ParseError(line, "IN Stmt Expected THEN Token");
			return false;
		}
		//if there is THEN Token 
		if (nextToken == THEN) 
		{
			//check if BlockIfStmt passes
			if (!BlockIfStmt(in, line)) {
				ParseError(line, "IN Stmt Expected BlockIfStmt To Work");
				return false;
			}
		}

		//else check that SimpleIfStmt passes
		else
		{
			if (!SimpleIfStmt(in, line)) 
			{
				ParseError(line, "IN Stmt Expected SimpleIfStmt To Work");
				return false;
			}
		}
	}

	//else if next Token is PRINT, check if PrintStmt function passes
	LexItem nextToken = Parser::GetNextToken(in, line);
	else if (nextToken == PRINT) //print statment block
	{
		//check PrintStmt passes
		if (!PrintStmt(in, line)) {
			ParseError(line, "IN Stmt Expected PrintStmt To Work");
			return false;
		}
	}
	//else error
	else 
	{
		ParseError(line, "IN Stmt Expected IDENT, IF, PRINT To Work");
		return false;
	}
	return true;
}

//SimpleStmt ::= AssigStmt | PrintStmt
bool SimpleStmt(istream& in, int& line) {

	//check if Token is PRINT
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken == PRINT) // to see if it is a print statement or assignment statement
	{
		//check PrintStmt passes
		if (!PrintStmt(in, line)) {
			ParseError(line, "IN SimpleStmt Expected PrintStmt To Work");
			return false;
		}
	}
	//else check AssignStmt passes'
	else 
	{
		if (!AssignStmt(in, line)) {
			ParseError(line, "IN SimpleStmt Expected AssignStmt To Work");
			return false;
		}
	}
	return true;
}

//BlockIfStmt ::= IF (RelExpr) THEN {Stmt} [ELSE {Stmt}] END IF
bool BlockIfStmt(istream& in, int& line) {

	//while loop to check Stmt function passes, end while loop if you get to ELSE or END Token
	while (true) 
	{
		if (!Stmt(in, line)) {
			ParseError(line, "IN BlockIfStmt Expected Stmt To Work");
			return false;
		}

		LexItem nextToken = Parser::GetNextToken(in, line);
		if (nextToken == ELSE || nextToken == END) break;
	}

	//Check optional ELSE Token
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken == ELSE) {
		//while loop to check Stmt function passes, end while loop if you get to END Token
		while (true) {
			if (!Stmt(in, line)) {
					ParseError(line, "IN BlockIfStmt Expected Stmt To Work");
					return false;
			}
			LexItem nextToken = Parser::GetNextToken(in, line);
			if (nextToken == ELSE || nextToken == END) break;
		}
	}

	//Check for END Token
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken != END) {
		ParseError(line, "IN BlockIfStmt Expected END Token");
		return false;
	}

	//Check for IF Token
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken != IF) {
		ParseError(line, "IN BlockIfStmt Expected IF Token");
		return false;
	}
	return true;
}

//SimpleIfStmt ::= IF (RelExpr) SimpleStmt
bool SimpleIfStmt(istream& in, int& line) { //checked IF token in stmt, and checked if simpleStmt passes too

	//Check SimpleStmt function passes
	if (!SimpleStmt(in, line)) {
		ParseError(line, "IN SimpleIfStmt Expected SimpleStmt To Work");
		return false;
	}
	return true;
}

//AssignStmt ::= Var = Expr
bool AssignStmt(istream& in, int& line) {

	//Check Var function passes
	if (!Var(in, line)) {
		ParseError(line, "IN AssignStmt Expected Var To Work");
		return false;
	}

	//Check for ASSOP Token
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken != ASSOP) {
		ParseError(line, "IN AssignStmt Expected ASSOP Token");
		return false;
	}

	//Check Expr function passes
	if (!Expr(in, line)) {
		ParseError(line, "IN AssignStmt Expected Expr To Work");
		return false;
	}
	return true;
}

//Var ::= IDENT
bool Var(istream& in, int& line) {

	//Check for IDENT Token
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken != IDENT)
	{
		ParseError(line, "IN Var Expected IDENT Token");
		return false;
	}
	return true;
}

//RelExpr ::= Expr [ ( == | < | > ) Expr ]
bool RelExpr(istream& in, int& line) {

	//Check Expr function passes
	if (!Expr(in, line)) {
		ParseError(line, "IN RelExpr Expected Expr To Work");
		return false;
	}

	//check for EQ or LTHAN or GTHAN Token
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken == EQ || nextToken == LTHAN || nextToken == GTHAN)
	{
		//Check Expr function passes
		if (!Expr(in, line)) {
			ParseError(line, "IN RelExpr Expected Expr To Work");
			return false;
		}
	}
	return true;
}

//Expr ::= MultExpr { ( + | - | // ) MultExpr }
bool Expr(istream& in, int& line) {

	//Check MultExpr function passes
	if (!MultExpr(in, line)) {
		ParseError(line, "IN Expr Expected MultExpr To Work");
		return false;
	}

	//while loop checking for PLUS or MINUS or CAT Token, break when token isnt one of those
	while (true) 
	{
		LexItem nextToken = Parser::GetNextToken(in, line);
		if (nextToken == PLUS || nextToken == MINUS || nextToken == CAT)
		{
			//After getting one of those Tokens make sure MultExpr function passes
			if (!MultExpr(in, line)) {
				ParseError(line, "IN Expr Expected MultExpr To Work");
				return false;
			}
		}
		else break;
	}
	return true;
}

//MultExpr ::= TermExpr { ( * | / ) TermExpr }
bool MultExpr(istream& in, int& line) {

	//Check TermExpr function passes
	if (!TermExpr(in, line)) {
		ParseError(line, "IN MultExpr Expected TermExpr To Work");
		return false;
	}

	//while loop checking for MULT or DIV Token, break when token isnt one of those
	while (true) {
		LexItem nextToken = Parser::GetNextToken(in, line);
		if (nextToken == MULT || nextToken == DIV) {
			//After getting one of those Tokens make sure TermExpr function passes
			if (!TermExpr(in, line)) {
				ParseError(line, "IN MultExpr Expected TermExpr To Work");
				return false;
			}
		}
		else {
			Parser::PushBackToken(nextToken);
			return true; //will return true if its not both mult or div
		}
	}
}

//TermExpr ::= SFactor { ** SFactor }
bool TermExpr(istream& in, int& line) {

	//Check SFactor function passes
	if (!SFactor(in, line)) {
		ParseError(line, "IN TermExpr Expected SFactor To Work");
		return false;
	}

	//while loop checking for POW Token, break when token isnt one of those
	while (true) {
		LexItem nextToken = Parser::GetNextToken(in, line);
		if (nextToken != POW) {
			Parser::PushBackToken(nextToken);
			break;
		}
		//After getting Token make sure SFactor function passes
		if (!SFactor(in, line)) {
			ParseError(line, "IN TermExpr Expected SFactor To Work");
			return false;
		}
	}
	return true;
}

//SFactor ::= [+ | -] Factor
bool SFactor(istream& in, int& line) {

	//Check for optional PLUS or MINUS Token, if none push it back
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken == PLUS || nextToken == MINUS)
	{
		//Check that Factor function passes
		if (!Factor(in, line)) {
			ParseError(line, "IN SFactor Expected Factor To Work");
			return false;
		}
	}
	else 
	{
		Parser::PushBackToken(nextToken);
	}
	return true;
}

//Factor ::= IDENT | ICONST | RCONST | SCONST | (Expr)
bool Factor(istream& in, int& line, int sign) { //return statment dont look right

	//CHECK for IDENT or ICONST or RCONST or SCONST Token
	LexItem nextToken = Parser::GetNextToken(in, line);
	if (nextToken == IDENT || nextToken == ICONST || nextToken == RCONST || nextToken == SCONST) 
	{
		return true;
	}

	//Else Check for LPAREN
	else if (nextToken == LPAREN)
	{
		//Check Expr function passes
		if (!Expr(in, line)) {
			ParseError(line, "IN Factor Expected Expr To Work");
			return false;
		}
		//Check for RPAREN Token
		LexItem nextToken = Parser::GetNextToken(in, line);
		if (nextToken != RPAREN) {
			ParseError(line, "IN Factor Expected RPAREN Token");
			return false;
		}
	}
	return false;
}
