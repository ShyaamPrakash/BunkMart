#include "product.h"

extern Manager m;

#include "ui.h"
#include <algorithm>


Ratings::Ratings()
{
    stars=0;
    buyerId="";
    message="";
}
Ratings::Ratings(int s, string b, string m)
{
    stars=s;
    buyerId=b;
    message=m;
}

void Ratings::display()
{
    printBoxHeader("RATING");
    printLine("Stars", to_string(stars), YELLOW);
    printLine("Buyer", buyerId, GREEN);
    printLine("Message", message, WHITE);
    printBoxFooter();
}

User::User()
{
    userId="";
    name="";
    phone="";
    location="";
    password="";
    balance=0.0;
}
void User::setDetails(string u,string n,string p,string l,string pw,double b)
{
    userId=u;
    name=n;
    phone=p;
    location=l;
    password=pw;
    balance=b;
}
string User::getUserId()
{
    return userId;
}
string User::getName()
{
    return name;
}
string User::getPhone()
{
    return phone;
}
string User::getLocation()
{
    return location;
}
void User::changeDetails()
{
    printBoxHeader("EDIT PROFILE");
    printMenu({"Name","Phone","Location","Password","Back"});
    int choice=safeInputInt();
    string *fields[]={&name,&phone,&location,&password};
    if(choice==5 || !cin) return;
    if(choice<1 || choice>4)
    {
        printStatus("Choose an option from 1 to 5",RED);
        return;
    }

    const char *prompts[]={"New name","New phone number","New location","New password"};
    printPrompt(prompts[choice-1]);
    string temp;
    if(!getline(cin,temp)) return;
    if(!validField(temp))
    {
        printStatus("Enter a value without |",RED);
        return;
    }
    *fields[choice-1]=temp;
    printStatus("Profile updated",GREEN);
}
double User::getBalance()
{
    return balance;
}

string User::getPassword()
{
    return password;
}

User::~User()
{

}





Seller::Seller()
{
    rating=0.0;
    totalSales=0;
}
void Seller::displayProfile()
{
    printBoxHeader("SELLER PROFILE");
    printLine("User ID",userId);
    printLine("Name", name, WHITE);
    printLine("Phone", phone, WHITE);
    printLine("Location", location, WHITE);
    printLine("Balance",formatAmount(balance),YELLOW);
    printLine("Rating",ratings.empty()?"No reviews yet":formatAmount(rating)+" / 5",YELLOW);
    printBoxFooter();
}

string Seller::getType()
{
    return "Seller";

}
void Seller::viewReviews()
{
    printBoxHeader("REVIEWS");
    printLine("Current rating",ratings.empty()?"No reviews yet":formatAmount(rating)+" / 5",YELLOW);

    for(auto i:ratings)
    {
        i.display();
    }
}
void Seller::postListing()
{
    string item,pickupArea,summary,deadline;
    printBoxHeader("POST LISTING");

    printPrompt("Product name");
    if(!getline(cin,item)) return;
    printPrompt("Quantity");
    int quantity=safeInputInt();
    printPrompt("Price");
    double price=safeInputDouble();
    printPrompt("Hostel or pickup spot");
    if(!getline(cin,pickupArea)) return;
    printPrompt("Pickup deadline (YYYY-MM-DD)");
    if(!getline(cin,deadline)) return;
    printPrompt("Summary");
    if(!getline(cin,summary)) return;

    if(!validField(item) || !validField(pickupArea))
    {
        printStatus("Enter a name and pickup spot without the | character",RED);
        return;
    }
    if(quantity<=0 || price<0)
    {
        printStatus("Quantity must be at least 1 and price must be 0 or more",RED);
        return;
    }
    if(!validDate(deadline) || deadline<today())
    {
        printStatus("Pickup date must be today or later (YYYY-MM-DD)",RED);
        return;
    }

    Product *listing=new Product(m.generateProductId(),userId,item,quantity,pickupArea,price,summary,deadline);
    m.addProduct(listing);
    listings.push_back(listing);
}

void Seller::changeListing()
{
    printBoxHeader("EDIT LISTING");
    printPrompt("Listing ID");
    int pid=safeInputInt();
    auto it=find_if(listings.begin(),listings.end(),[&](Product *p){return p->getId()==pid;});
    if(it==listings.end())
    {
        printStatus("Listing not found",RED);
        return;
    }

    printPrompt("New quantity");
    int newquantity=safeInputInt();
    printPrompt("New price");
    double newprice=safeInputDouble();
    printPrompt("New pickup deadline (YYYY-MM-DD or blank to keep)");
    string deadline;
    if(!getline(cin,deadline)) return;
    if(newquantity<0 || newprice<0 || (!deadline.empty() && (!validDate(deadline) || deadline<today())))
    {
        printStatus("Check the quantity, price and pickup date",RED);
        return;
    }

    (*it)->quantity=newquantity;
    (*it)->price=newprice;
    if(!deadline.empty()) (*it)->setPickupDeadline(deadline);
    printStatus("Listing updated",GREEN);
}
void Seller::removeListing(Product *p)
{
    for(auto i=listings.begin();i!=listings.end();)
    {
        if((*i)->getId()==p->getId())
        {
            i=listings.erase(i);
            break;
        }
        else
        {
            i++;
        }
    }
}
float Seller::getRating()
{
    return rating;
}
void Seller::updateRatings(int r,string b,string m)
{
    ratings.emplace_back(r,b,m);
    double ra=0;
    for(auto i:ratings)
    {
        ra+=i.stars;
    }
    rating=ra/ratings.size();
}

vector<Product*> Seller::getListings()
{
    return listings;
}

void Seller::addListing(Product* p)
{
    listings.push_back(p);
}







Buyer::Buyer()
{

}
void Buyer::displayProfile()
{
    printBoxHeader("BUYER PROFILE");
    printLine("User ID",userId);
    printLine("Name", name, WHITE);
    printLine("Location", location, WHITE);
    printLine("Balance",formatAmount(balance),YELLOW);
    printBoxFooter();
}

string Buyer::getType()
{
    return "Buyer";
}

void Buyer::addToWishlist(Product* p)
{
    if(find(wishlist.begin(),wishlist.end(),p)!=wishlist.end())
    {
        printStatus("Already in wishlist",YELLOW);
        return;
    }
    wishlist.push_back(p);
    printStatus("Added to wishlist",GREEN);
}
void Buyer::viewWishlist()
{
    printBoxHeader("WISHLIST");
    if(wishlist.empty())
    {
        printStatus("Wishlist is empty",YELLOW);
        return;
    }
    for(auto p:wishlist) p->display();
}



vector<Product*> Buyer::getWishlist()
{
    return wishlist;
}



