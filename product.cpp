#include "product.h"


#include "ui.h"
#include <algorithm>
#include <cctype>
#include <stdexcept>

string today()
{
    time_t now=time(nullptr);
    char date[11];
    tm *local=localtime(&now);
    if(!local || !strftime(date,sizeof(date),"%Y-%m-%d",local))
        throw runtime_error("Could not read current date");
    return date;
}

bool validDate(const string &date)
{
    if(date.size()!=10 || date[4]!='-' || date[7]!='-') return false;
    for(size_t i=0;i<date.size();i++)
    {
        if(i!=4 && i!=7 && !isdigit(static_cast<unsigned char>(date[i]))) return false;
    }
    int year=stoi(date.substr(0,4)),month=stoi(date.substr(5,2)),day=stoi(date.substr(8,2));
    if(year==0 || month<1 || month>12 || day<1) return false;
    const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    bool leap=year%4==0 && (year%100!=0 || year%400==0);
    return day<=days[month-1]+(month==2 && leap);
}

Product::Product()
{
    id=0;
    sellerId="";
    name="";
    quantity=0;
    location="";
    price=0.0;
    summary="";
}
Product::Product(int i,string s,string n,int q,string l,double p,string sm,string deadline)
{
    id=i;
    sellerId=s;
    name=n;
    quantity=q;
    location=l;
    price=p;
    summary=sm;
    pickupDeadline=deadline;
}

int Product::getId()
{
    return id;
}
string Product::getName()
{
    return name;
}
string Product::getSellerId()
{
    return sellerId;
}
int Product::getQuantity()
{
    return quantity;
}
double Product::getPrice()
{  
    return price;
}
string Product::getSummary()
{
    return summary;
}
string Product::getLocation()
{
    return location;
}
const string &Product::getPickupDeadline() const
{
    return pickupDeadline;
}
void Product::setPickupDeadline(string deadline)
{
    pickupDeadline=deadline;
}
bool Product::isAvailable() const
{
    return quantity>0 && (pickupDeadline.empty() || pickupDeadline>=today());
}
void Product::reduceQuantity()
{
    quantity--;
}
void Product::display()
{
    printBoxHeader("LISTING");
    printLine("Item",name);
    printLine("Listing ID", to_string(id), WHITE);
    printLine("Pickup area",location,WHITE);
    printLine("Pickup by",pickupDeadline.empty()?"Ask seller":pickupDeadline,YELLOW);
    printLine("Quantity",to_string(quantity),WHITE);
    if(!isAvailable()) printStatus("Unavailable for pickup",RED);
    printLine("Price",formatAmount(price),YELLOW);
    printLine("Summary",summary);
    printBoxFooter();
}

Transaction::Transaction()
{
    sellerId="";
    buyerId="";
    productId=7;
    date="1";
    amount=0;
}
Transaction::Transaction(string sid,string bid,int pid,string d,double amt,string name)
{
    sellerId=sid;
    buyerId=bid;
    productId=pid;
    date=d;
    amount=amt;
    productName=name;
}
void Transaction::display()
{
    printBoxHeader("TRANSACTION");
    printLine("Seller", sellerId, WHITE);
    printLine("Buyer", buyerId, WHITE);
    printLine("Product", productName.empty()?to_string(productId):productName, WHITE);
    printLine("Date", date, WHITE);
    printLine("Amount",formatAmount(amount),YELLOW);
    printBoxFooter();
}

Message::Message()
{
    senderId="";
    receiverId="";
    message="";
    productId=0;
    date="";
}
Message::Message(string s,string r,string m,int p,string d)
{
    senderId=s;
    receiverId=r;
    message=m;
    productId=p;
    date=d;
}
void Message::display()
{
    printBoxHeader("MESSAGE");
    printLine("Sender", senderId, WHITE);
    printLine("Receiver", receiverId, WHITE);
    printLine("Message",message);
    printLine("Date", date, WHITE);
    if(productId>=0) printLine("Product",to_string(productId));
    printBoxFooter();
}

Manager::~Manager()
{
    clear();
}
void Manager::clear()
{
    for(auto u:users) delete u;
    for(auto p:products) delete p;
    users.clear();
    products.clear();
    transactions.clear();
    messages.clear();
}

void Manager::addUser(User * np)
{
    users.push_back(np);
    printStatus("Account created",GREEN);
}
void Manager::addProduct(Product * np)
{
    products.push_back(np);
    printStatus("Listing posted",GREEN);
}

User* Manager::findUser(string un)
{
    for(auto i:users)
    {
        if(i->userId==un)
        {
            return i;
        }
    }
    return NULL;
}
Product* Manager::findProduct(int pn)
{
    for(auto i:products)
    {
        if(i->id==pn)
        {
            return i;
        }
    }
    return NULL;
}

void Manager::showProducts()
{
    printBoxHeader("ALL LISTINGS");
    if(products.empty()) printStatus("No listings yet",YELLOW);
    for(auto i:products)
    {
        i->display();
    }
}
void Manager::showMessages()
{
    printBoxHeader("MESSAGES");
    if(messages.empty()) printStatus("No messages yet",YELLOW);
    for(auto i:messages)
    {
        i.display();
    }
}

void Manager::showTransactions()
{
    printBoxHeader("TRANSACTIONS");
    if(transactions.empty()) printStatus("No transactions yet",YELLOW);
    for(auto i:transactions)
    {
        i.display();
    }
}

void Manager::placeOrder(User* u, Product* p)
{
    if (!u || !p) return;

    Buyer* b = dynamic_cast<Buyer*>(u);
    if (!b)
    {
        printStatus("Only buyers can place orders",RED);
        return;
    }

    if (!p->isAvailable())
    {
        printStatus("Product is sold out or the pickup deadline has passed",RED);
        return;
    }
    if (b->getBalance() < p->getPrice())
    {
        printStatus("Insufficient balance",RED);
        return;
    }

    string sid = p->getSellerId();
    Seller* seller = dynamic_cast<Seller*>(findUser(sid));

    if (!seller)
    {
        printStatus("Seller not found",RED);
        return;
    }

    if (seller->getUserId() == b->getUserId())
    {
        printStatus("You cannot buy your own product",RED);
        return;
    }

    double price=p->getPrice();
    if(!isfinite(seller->balance+price))
    {
        printStatus("Seller balance limit reached",RED);
        return;
    }

    transactions.emplace_back(seller->getUserId(),b->getUserId(),p->getId(),today(),price,p->getName());
    b->balance-=price;
    seller->balance+=price;
    seller->totalSales++;
    p->reduceQuantity();
    if(p->getQuantity()==0) removeProduct(p);

    printStatus("Order placed",GREEN);
}
int Manager::generateProductId()
{
    int last=0;
    for(auto p:products) last=max(last,p->getId());
    for(const auto &t:transactions) last=max(last,t.productId);
    for(const auto &message:messages) last=max(last,message.productId);
    if(last>=numeric_limits<int>::max()-1) throw runtime_error("No listing IDs left");
    return last+1;
}
void Manager::sendMessage(User *u,Product *p,string date)
{
    string id;
    int productId;
    if(u->getType()=="Buyer")
    {
        if(!p || !p->isAvailable()) return;
        id=p->getSellerId();
        productId=p->getId();
    }
    else
    {
        printPrompt("Recipient user ID");
        if(!getline(cin,id)) return;
        productId=-1;
    }
    User *receiver=findUser(id);
    if(!receiver)
    {
        printStatus("No such user",RED);
        return;
    }
    if(u->getType()==receiver->getType() && u->getType()=="Buyer")
    {
        printStatus("Buyers can only message sellers",RED);
        return;
    }

    printPrompt("Message");
    string text;
    if(!getline(cin,text)) return;
    if(text.find_first_not_of(" \t")==string::npos)
    {
        printStatus("Enter a message before sending",RED);
        return;
    }

    messages.emplace_back(u->userId,receiver->userId,text,productId,date);
    printStatus("Message sent",GREEN);
}

void Manager::reviewPurchase(User *u)
{
    printBoxHeader("ORDER HISTORY AND REVIEWS");
    vector<const Transaction *> history;
    for(const auto &t:transactions)
    {
        if(t.buyerId!=u->getUserId()) continue;
        history.push_back(&t);
        string item=t.productName.empty()?"Product "+to_string(t.productId):t.productName;
        printOption(static_cast<int>(history.size()),item+" from "+t.sellerId+" | "+t.date+" | "+formatAmount(t.amount));
    }

    if(history.empty())
    {
        printStatus("No purchases yet",YELLOW);
        return;
    }
    printPrompt("Choose an order to review (0 to go back)");
    int selected=safeInputInt();
    if(!cin || selected==0) return;
    if(selected<0 || static_cast<size_t>(selected)>history.size())
    {
        printStatus("Choose an order from the list",RED);
        return;
    }

    Seller *s=dynamic_cast<Seller*>(findUser(history[selected-1]->sellerId));
    if(!s)
    {
        printStatus("That seller account is gone",RED);
        return;
    }

    printPrompt("Stars (1 to 5)");
    int stars=safeInputInt();
    if(stars<1 || stars>5)
    {
        printStatus("Enter a rating from 1 to 5",RED);
        return;
    }
    printPrompt("Message");
    string message;
    if(!getline(cin,message)) return;
    s->updateRatings(stars,u->getUserId(),message);
    printStatus("Review added",GREEN);
}

void Manager::removeProduct(Product* p)
{
    auto it=find(products.begin(),products.end(),p);
    if(it==products.end()) return;

    for(auto u:users)
    {
        if(auto s=dynamic_cast<Seller*>(u)) s->removeListing(p);
        if(auto b=dynamic_cast<Buyer*>(u))
        {
            auto &wishlist=b->wishlist;
            wishlist.erase(remove(wishlist.begin(),wishlist.end(),p),wishlist.end());
        }
    }
    products.erase(it);
    delete p;
}

bool Manager::removeUser(const string &id)
{
    auto it=find_if(users.begin(),users.end(),[&](User *u){return u->getUserId()==id;});
    if(it==users.end()) return false;
    for(size_t i=products.size();i>0;i--)
    {
        if(products[i-1]->getSellerId()==id) removeProduct(products[i-1]);
    }
    delete *it;
    users.erase(it);
    return true;
}

void Manager::checkMessage(User * u)
{
    printBoxHeader("INBOX");
    bool found=false;
    for(auto &message:messages)
    {
        if(message.receiverId==u->getUserId())
        {
            message.display();
            found=true;
        }
    }
    if(!found) printStatus("No messages yet",YELLOW);
}