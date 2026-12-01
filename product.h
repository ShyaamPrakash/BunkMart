#ifndef PRODUCT_H
#define PRODUCT_H

#include "user.h"
#include<ctime>

string today();
bool validDate(const string &);

class Product
{
    protected:
        int id;
        string sellerId;
        string name;
        string location;
        string summary;
        string pickupDeadline;

    public:
        int quantity;
        double price;
        Product();
        Product(int i,string s,string n,int q,string l,double p,string sm,string deadline="");

        int getId();
        string getName();
        string getSellerId();
        int getQuantity();
        double getPrice();
        string getSummary();
        string getLocation();
        const string &getPickupDeadline() const;
        void setPickupDeadline(string);
        bool isAvailable() const;

        void reduceQuantity();

        void display();

    friend class Manager;


};

class Transaction
{

    protected:
        string sellerId;
        string buyerId;
        int productId;
        string date;
        double amount;
        string productName;
        friend class Manager;

    public:
        Transaction();
        Transaction(string,string,int,string,double,string name="");

        void display();
        friend void saveData();
        friend void loadData();
};

class Message
{
    protected:
        string senderId;
        string receiverId;
        string message;
        int productId;
        string date;
    public:
        Message();
        Message(string,string,string,int,string);
        void display();
        friend void saveData();
        friend void loadData();
        friend class Manager;
};

class Manager
{
    public:
        vector<User *> users;
        vector<Product *> products;
        vector<Transaction> transactions;
        vector<Message> messages;
        ~Manager();
        void clear();
        void addUser(User *);
        void addProduct(Product *);

        User* findUser(string);
        Product* findProduct(int);


        void showProducts();
        void showMessages();
        void showTransactions();

        int generateProductId();

        void removeProduct(Product *);
        bool removeUser(const string &);


        void placeOrder(User *,Product *);
        void sendMessage(User *,Product *,string d);
        void reviewPurchase(User *);

        void checkMessage(User *);
        friend void saveData();
        friend void loadData();
    
};

#endif