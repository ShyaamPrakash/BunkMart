#ifndef UI_H
#define UI_H

#include <iomanip>
#include <initializer_list>
#include <iostream>
#include <sstream>
#include <cmath>

using namespace std;

inline int safeInputInt()
{
    string line;
    if(!getline(cin,line)) return -1;
    istringstream in(line);
    int value;
    if(!(in>>value)) return -1;
    in>>ws;
    if(!in.eof()) return -1;
    return value;
}

inline double safeInputDouble()
{
    string line;
    if(!getline(cin,line)) return -1;
    istringstream in(line);
    double value;
    if(!(in>>value) || !isfinite(value)) return -1;
    in>>ws;
    if(!in.eof()) return -1;
    return value;
}

inline bool validField(const string &value)
{
    return value.find_first_not_of(" \t")!=string::npos && value.find('|')==string::npos;
}

enum Color { RED,GREEN,YELLOW,CYAN,WHITE };
inline bool terminalColors=false;
inline bool interactivePrompts=false;

inline const char *tone(Color color)
{
    const char *codes[]={"\033[91m","\033[92m","\033[93m","\033[96m",""};
    return terminalColors?codes[color]:"";
}

inline const char *resetTone()
{
    return terminalColors?"\033[0m":"";
}

inline string displayText(string value)
{
    for(char &c:value)
    {
        unsigned char byte=static_cast<unsigned char>(c);
        if(byte<32 || byte==127) c=' ';
    }
    return value;
}

inline string formatAmount(double amount)
{
    ostringstream out;
    out<<fixed<<setprecision(2)<<amount;
    return out.str();
}

inline void printLine(const string &label,const string &value,Color color=WHITE)
{
    cout<<"| "<<label<<": "<<tone(color)<<displayText(value)<<resetTone()<<'\n';
}

inline void printBoxFooter()
{
    cout<<tone(CYAN)<<"================================================"<<resetTone()<<'\n';
}

inline void printBoxHeader(const string &title)
{
    cout<<'\n';
    printBoxFooter();
    cout<<tone(CYAN)<<"| "<<title<<resetTone()<<'\n';
    printBoxFooter();
}

inline void printOption(int number,const string &label,Color color=WHITE)
{
    cout<<"| "<<setw(3)<<number<<". "<<tone(color)<<displayText(label)<<resetTone()<<'\n';
}

inline void printPrompt(const string &label)
{
    cout<<tone(CYAN)<<"> "<<label<<": "<<resetTone();
    if(!interactivePrompts) cout<<'\n';
    cout<<flush;
}

inline void printMenu(initializer_list<const char *> options)
{
    int number=1;
    for(auto label:options) printOption(number++,label);
    printBoxFooter();
    printPrompt("Choice");
}

inline void printStatus(const string &message,Color color)
{
    const char *label=color==RED?"Error":color==GREEN?"OK":"Info";
    cout<<tone(color)<<label<<resetTone()<<": "<<displayText(message)<<'\n';
}

#endif
