#ifndef USER_H
#define USER_H

#include<iostream>
using namespace std;
#include <limits>
#include<string>
#include<vector>

class Product;
class Manager;

class Ratings
{
    public:
        int stars;
        string buyerId;
        string message;
        Ratings();
        Ratings(int,string,string);
        void display();

};

class User
{
    protected:
        string userId;
        string name;
        string phone;
        string location;
        string password;
        double balance;
        
    public:
        User();
        virtual ~User();

        void setDetails(string,string,string,string,string,double);
        string getUserId();
        string getName();
        string getPhone();
        string getLocation();
        string getPassword();

        void changeDetails();

        double getBalance();


        virtual void displayProfile()=0;
        virtual string getType()=0;

        
        
    friend class Manager;
    friend void sellerMenu(User *);
    friend void buyerMenu(User *);

};

class Seller:public User
{
    protected:
        vector<Ratings>ratings;
        float rating;
        int totalSales;
        vector <Product*> listings;
    public:
        Seller();
        void displayProfile() override;
        string getType() override;

        void postListing();
        void changeListing();
        void removeListing(Product *);
        float getRating();
        void updateRatings(int,string,string);
        void viewReviews();

        vector<Product*> getListings();
        void addListing(Product* p);

    friend class Manager;
    friend void sellerMenu(User *);
    friend void saveData();
    friend void loadData();
    
};

class Buyer:public User
{

    public:
        vector <Product*> wishlist;

        Buyer();
        void displayProfile() override;
        string getType() override;

        void addToWishlist(Product*);
        void viewWishlist();
        vector<Product*>getWishlist();
    friend class Manager;
};

#endif