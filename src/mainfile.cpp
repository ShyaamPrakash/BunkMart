#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "product.h"

#include "ui.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <stdexcept>

Manager m;
string adminPassword;
static filesystem::path dataFolder;

void setupTerminal()
{
#ifdef _WIN32
    DWORD outputMode=0,inputMode=0;
    HANDLE output=GetStdHandle(STD_OUTPUT_HANDLE);
    bool terminalOutput=GetConsoleMode(output,&outputMode)!=0;
    interactivePrompts=terminalOutput && GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&inputMode);
    terminalColors=terminalOutput && !getenv("NO_COLOR") &&
                   SetConsoleMode(output,outputMode|ENABLE_PROCESSED_OUTPUT|ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#else
    bool terminalOutput=isatty(STDOUT_FILENO);
    interactivePrompts=terminalOutput && isatty(STDIN_FILENO);
    const char *term=getenv("TERM");
    terminalColors=terminalOutput && !getenv("NO_COLOR") && term && string(term)!="dumb";
#endif
}

string loadAdminPassword(const filesystem::path &envFile)
{
    ifstream env(envFile);
    string line;
    const string prefix="ADMIN_PASSWORD=";
    while(getline(env,line))
    {
        if(!line.empty() && line.back()=='\r') line.pop_back();
        if(line.compare(0,prefix.size(),prefix)==0) return line.substr(prefix.size());
    }
    return "";
}

// Escape the separators so they can appear in review text.
string reviewField(const string &value,bool encode)
{
    const string characters="%|~,";
    const string codes="0123";
    string result;
    for(size_t i=0;i<value.size();i++)
    {
        size_t pos=characters.find(value[i]);
        if(encode && pos!=string::npos)
        {
            result+='%';
            result+=codes[pos];
        }
        else
        {
            size_t code=string::npos;
            if(!encode && value[i]=='%' && i+1<value.size()) code=codes.find(value[i+1]);
            if(code!=string::npos)
            {
                result+=characters[code];
                i++;
            }
            else result+=value[i];
        }
    }
    return result;
}

void saveData()
{
    try
    {
        ofstream fu(dataFolder/"users.txt.tmp"), fp(dataFolder/"products.txt.tmp"),
                 ft(dataFolder/"transactions.txt.tmp"), fm(dataFolder/"messages.txt.tmp");

        if (!fu || !fp || !ft || !fm)
            throw runtime_error("Could not open temporary data files");

        fu<<setprecision(numeric_limits<double>::max_digits10);
        fp<<setprecision(numeric_limits<double>::max_digits10);
        ft<<setprecision(numeric_limits<double>::max_digits10);

        for (auto u : m.users)
        {
            fu << u->getUserId() << "|" << u->getName() << "|" << u->getPhone() << "|"
               << u->getLocation() << "|" << u->getPassword() << "|" << u->getBalance()
               << "|" << u->getType();

            if (u->getType() == "Buyer")
            {
                Buyer *b = (Buyer *)u;
                fu << "|W:";

                for (auto p : b->getWishlist())
                    fu << p->getId() << ",";
            }
            else
            {
                Seller *s = (Seller *)u;

                fu << "|L:";
                for (auto p : s->getListings())
                    fu << p->getId() << ",";

                fu << "|R2:";
                for (auto r : s->ratings)
                {
                    fu << r.stars << "~" << reviewField(r.buyerId,true) << "~" << reviewField(r.message,true) << ",";
                }
            }

            fu << "\n";
        }

        for (auto p : m.products)
        {
            fp << "v2|" << p->getId() << "|" << p->getName() << "|" << p->getSellerId()
               << "|" << p->getQuantity() << "|" << p->getPrice() << "|" << p->getLocation() << "|" << p->getPickupDeadline() << "|" << p->getSummary() << "\n";
        }

        for (auto t : m.transactions)
        {
            ft << t.sellerId << "|" << t.buyerId << "|" << t.productId << "|"
               << t.date << "|" << t.amount << "|" << t.productName << "\n";
        }

        for (auto msg : m.messages)
        {
            fm << msg.senderId << "|" << msg.receiverId << "|" << msg.productId<< "|" << msg.date << "|" << msg.message << "\n";
        }

        fu.close();
        fp.close();
        ft.close();
        fm.close();
        if(!fu || !fp || !ft || !fm) throw runtime_error("Could not write data files");

        for(const string file:{"users.txt","products.txt","transactions.txt","messages.txt"})
            filesystem::rename(dataFolder/(file+".tmp"),dataFolder/file);
    }
    catch (...)
    {
        for(const string file:{"users.txt.tmp","products.txt.tmp","transactions.txt.tmp","messages.txt.tmp"})
        {
            error_code error;
            filesystem::remove(dataFolder/file,error);
        }
        throw;
    }
}

static ifstream openDataFile(const char *name)
{
    filesystem::path file=dataFolder/name;
    ifstream input(file);
    if(!input && filesystem::exists(file)) throw runtime_error(string("Could not open ")+name);
    return input;
}

void loadData()
{
    ifstream fu=openDataFile("users.txt"),fp=openDataFile("products.txt"),
             ft=openDataFile("transactions.txt"),fm=openDataFile("messages.txt");
    Manager loaded;
    string line;
    vector<pair<User *, string>> pendingLinks;

    while (getline(fu, line))
    {
        try
        {
            stringstream ss(line);
            string id, na, ph, loc, pw, balstr, type, extra;

            getline(ss, id, '|');
            getline(ss, na, '|');
            getline(ss, ph, '|');
            getline(ss, loc, '|');
            getline(ss, pw, '|');
            getline(ss, balstr, '|');
            getline(ss, type, '|');
            getline(ss, extra);

            double bal = stod(balstr);

            if(!validField(id) ||
               !isfinite(bal) || bal<0 || (type!="Buyer" && type!="Seller") || loaded.findUser(id))
                throw runtime_error("Invalid user");
            User *u;

            if (type == "Buyer")
            {
                Buyer *b = new Buyer;
                b->setDetails(id, na, ph, loc, pw, bal);
                u = b;
            }
            else
            {
                Seller *s = new Seller;
                s->setDetails(id, na, ph, loc, pw, bal);
                u = s;
            }

            loaded.users.push_back(u);
            pendingLinks.push_back({u, extra});
        }
        catch (...)
        {
            printStatus("Error loading user",YELLOW);
        }
    }

    while (getline(fp, line))
    {
        try
        {
            stringstream ss(line);
            string pid, name, sid, qstr, pricestr, summ, loc,deadline;

            getline(ss, pid, '|');
            bool v2=pid=="v2";
            if(v2) getline(ss,pid,'|');
            getline(ss, name, '|');
            getline(ss, sid, '|');
            getline(ss, qstr, '|');
            getline(ss, pricestr, '|');
            getline(ss, loc, '|');
            if(v2) getline(ss,deadline,'|');
            getline(ss, summ);

            int id=stoi(pid),quantity=stoi(qstr);
            double price=stod(pricestr);
            Seller *seller=dynamic_cast<Seller*>(loaded.findUser(sid));
            if(!seller || id<0 || id==numeric_limits<int>::max() || quantity<0 ||
               price<0 || !isfinite(price) || (!deadline.empty() && !validDate(deadline)) || loaded.findProduct(id))
                throw runtime_error("Invalid product");

            Product *p = new Product(id,sid,name,quantity,loc,price,summ,deadline);
            loaded.products.push_back(p);
            seller->addListing(p);
        }
        catch (...)
        {
            printStatus("Error loading product",YELLOW);
        }
    }

    for (auto &pr : pendingLinks)
    {
        Buyer *buyer=dynamic_cast<Buyer*>(pr.first);
        Seller *seller=dynamic_cast<Seller*>(pr.first);
        stringstream ss(pr.second);
        string part;

        while(getline(ss,part,'|'))
        {
            bool wishlist=buyer && part.compare(0,2,"W:")==0;
            bool escaped=part.compare(0,3,"R2:")==0;
            bool ratings=seller && (escaped || part.compare(0,2,"R:")==0);
            if(!wishlist && !ratings) continue;

            stringstream entries(part.substr(escaped?3:2));
            string entry;
            while(getline(entries,entry,','))
            {
                if(entry.empty()) continue;
                try
                {
                    if(wishlist)
                    {
                        Product *p=loaded.findProduct(stoi(entry));
                        auto &items=buyer->wishlist;
                        if(p && find(items.begin(),items.end(),p)==items.end()) items.push_back(p);
                    }
                    else
                    {
                        stringstream review(entry);
                        string stars,buyerId,message;
                        getline(review,stars,'~');
                        getline(review,buyerId,'~');
                        getline(review,message);
                        int rating=stoi(stars);
                        if(rating<1 || rating>5 || buyerId.empty()) throw runtime_error("Invalid rating");
                        if(escaped)
                        {
                            buyerId=reviewField(buyerId,false);
                            message=reviewField(message,false);
                        }
                        seller->updateRatings(rating,buyerId,message);
                    }
                }
                catch (const logic_error &)
                {
                    printStatus("Invalid saved wishlist or review entry",YELLOW);
                }
                catch (const runtime_error &)
                {
                    printStatus("Invalid saved wishlist or review entry",YELLOW);
                }
            }
        }
    }

    while (getline(ft, line))
    {
        try
        {
            stringstream ss(line);
            string sid, bid, pid, date, amt,name;

            getline(ss, sid, '|');
            getline(ss, bid, '|');
            getline(ss, pid, '|');
            getline(ss, date, '|');
            getline(ss, amt, '|');
            getline(ss,name);

            int productId=stoi(pid);
            double amount=stod(amt);
            if(sid.empty() || bid.empty() || productId<0 || productId==numeric_limits<int>::max() ||
               !isfinite(amount) || amount<0) throw runtime_error("Invalid transaction");
            loaded.transactions.emplace_back(sid,bid,productId,date,amount,name);
        }
        catch (...)
        {
            printStatus("Error loading transaction",YELLOW);
        }
    }

    while (getline(fm, line))
    {
        try
        {
            stringstream ss(line);
            string s, r, p, d, msg;

            getline(ss, s, '|');
            getline(ss, r, '|');
            getline(ss, p, '|');
            getline(ss, d, '|');
            getline(ss, msg);

            int productId=stoi(p);
            if(s.empty() || r.empty() || productId<-1 || productId==numeric_limits<int>::max())
                throw runtime_error("Invalid message");
            loaded.messages.emplace_back(s,r,msg,productId,d);
        }
        catch (...)
        {
            printStatus("Error loading message",YELLOW);
        }
    }

    if((fu.is_open() && !fu.eof()) || (fp.is_open() && !fp.eof()) ||
       (ft.is_open() && !ft.eof()) || (fm.is_open() && !fm.eof()))
        throw runtime_error("Could not read data files");

    m.users.swap(loaded.users);
    m.products.swap(loaded.products);
    m.transactions.swap(loaded.transactions);
    m.messages.swap(loaded.messages);
}

void registerUser(const string &userId)
{
    try
    {
        string name, phone, location, pw;
        double balance = 0.0;
        int choice;

        printPrompt("Name");
        if(!getline(cin,name)) return;

        printPrompt("Phone number");
        if(!getline(cin,phone)) return;

        printPrompt("Hostel or location");
        if(!getline(cin,location)) return;

        printPrompt("Password");
        if(!getline(cin,pw)) return;

        printBoxHeader("ACCOUNT TYPE");
        printMenu({"Buyer","Seller","Back"});
        choice = safeInputInt();
        if(!cin || choice==3) return;
        if(choice!=1 && choice!=2)
        {
            printStatus("Choose Buyer, Seller or Back",RED);
            return;
        }
        if(!validField(userId) ||
           !validField(name) || !validField(phone) || !validField(location) || !validField(pw))
        {
            printStatus("Fill in every field and leave out the | character",RED);
            return;
        }

        User *u=choice==2?static_cast<User*>(new Seller):new Buyer;
        u->setDetails(userId,name,phone,location,pw,balance);
        m.addUser(u);
    }
    catch (...)
    {
        printStatus("Error creating user",RED);
    }
}

void buyerMenu(User *u)
{
    int choice=0;
    do
    {
        try
        {
            printBoxHeader("BUYER MENU");
            printMenu({"Browse listings","Add to balance","View wishlist","Message a seller","Order history and reviews",
                       "View profile","Edit profile","View inbox","Log out"});

            choice = safeInputInt();
            if(!cin) return;

            Buyer *b = dynamic_cast<Buyer *>(u);

            switch (choice)
            {
            case 1:
            {
                printBoxHeader("AVAILABLE LISTINGS");
                vector<Product *> available;
                for(auto p:m.products)
                {
                    if(p->isAvailable()) available.push_back(p);
                }
                stable_sort(available.begin(),available.end(),[](Product *a,Product *b)
                {
                    const string &first=a->getPickupDeadline(),&second=b->getPickupDeadline();
                    return !first.empty() && (second.empty() || first<second);
                });
                if(available.empty())
                {
                    printStatus("No listings available for pickup",YELLOW);
                    break;
                }
                int counter=1;
                for(auto p:available)
                {
                    printOption(counter++,p->getName()+" | "+p->getLocation()+" | "+
                                (p->getPickupDeadline().empty()?"Ask seller":"Pickup by "+p->getPickupDeadline()),YELLOW);
                }

                printPrompt("Listing number (0 to go back)");
                int listingNumber = safeInputInt();
                if (!cin || listingNumber==0)
                {
                    break;
                }
                if (listingNumber > 0 && static_cast<size_t>(listingNumber) <= available.size())
                {
                    Product *listing=available[listingNumber - 1];
                    listing->display();

                    printMenu({"Buy","Add to wishlist","Back to buyer menu"});
                    int action = safeInputInt();

                    if (action == 1)
                        m.placeOrder(u,listing);
                    else if (action == 2)
                        b->addToWishlist(listing);
                    else if(cin && action!=3)
                        printStatus("Choose an option from 1 to 3",RED);
                }
                else
                {
                    printStatus("Listing does not exist",RED);
                }
                break;
            }

            case 2:
            {
                printPrompt("Amount to add");
                double amount = safeInputDouble();
                if(amount<=0 || !isfinite(u->balance+amount))
                {
                    printStatus("Enter an amount greater than 0",RED);
                    break;
                }
                u->balance += amount;

                printStatus("Balance updated to "+formatAmount(u->balance),GREEN);
                break;
            }

            case 3:
            {
                b->viewWishlist();
                break;
            }

            case 4:
            {
                int pid;
                printPrompt("Listing ID");
                pid = safeInputInt();

                Product *listing = m.findProduct(pid);
                if (listing && listing->isAvailable())
                {
                    m.sendMessage(u,listing,today());
                }
                else
                {
                    printStatus("Listing is unavailable",RED);
                }
                break;
            }

            case 5:
            {
                m.reviewPurchase(u);
                break;
            }

            case 6:
                u->displayProfile();
                break;
            case 7:
                u->changeDetails();
                break;
            case 8:
                m.checkMessage(u);
                break;
            case 9:
                break;
            default:
                printStatus("Invalid choice",RED);
                break;
            }
        }
        catch (...)
        {
            printStatus("Buyer action failed",RED);
        }

    } while (choice != 9);
}

void sellerMenu(User *u)
{
    int choice=0;
    Seller *s = dynamic_cast<Seller *>(u);

    do
    {
        try
        {
            printBoxHeader("SELLER MENU");
            printMenu({"Post listing","View my listings","Edit listing","Remove listing","View reviews",
                       "View profile","Edit profile","View inbox","Send a message","Log out"});

            choice = safeInputInt();
            if(!cin) return;

            switch (choice)
            {
            case 1:
                s->postListing();
                break;

            case 2:
                printBoxHeader("MY LISTINGS");
                if(s->listings.empty()) printStatus("You have no listings yet",YELLOW);
                for (auto i : s->listings)
                {
                    i->display();
                }
                break;

            case 3:
                s->changeListing();
                break;

            case 4:
            {
                int id;
                printPrompt("Listing ID to remove");
                id = safeInputInt();

                Product *p = m.findProduct(id);
                if (p && p->getSellerId()==s->getUserId())
                {
                    m.removeProduct(p);
                    printStatus("Listing removed",GREEN);
                }
                else
                {
                    printStatus("Listing not found",RED);
                }
                break;
            }

            case 5:
                s->viewReviews();
                break;

            case 6:
                s->displayProfile();
                break;
            case 7:
                u->changeDetails();
                break;
            case 8:
                m.checkMessage(u);
                break;
            case 9:
                m.sendMessage(u, nullptr, today());
                break;
            case 10:
                break;

            default:
                printStatus("Invalid choice",RED);
            }
        }
        catch (...)
        {
            printStatus("Seller action failed",RED);
        }

    } while (choice != 10);
}

void adminMenu()
{
    int choice=0;
    do
    {
        try
        {
            printBoxHeader("ADMIN MENU");
            printMenu({"View users","View listings","View transactions","View messages","Delete user",
                       "Delete listing","Save data","Reload saved data","Log out"});

            choice = safeInputInt();
            if(!cin) return;

            switch (choice)
            {
            case 1:
                printBoxHeader("USERS");
                if(m.users.empty()) printStatus("No users yet",YELLOW);
                for (auto i : m.users)
                {
                    i->displayProfile();
                }
                break;

            case 2:
                m.showProducts();
                break;

            case 3:
                m.showTransactions();
                break;

            case 4:
                m.showMessages();
                break;

            case 5:
            {
                string id;
                printPrompt("User ID to delete");
                if(!getline(cin,id)) return;
                if(m.removeUser(id)) printStatus("User removed",GREEN);
                else printStatus("User not found",RED);
                break;
            }

            case 6:
            {
                int id;
                printPrompt("Listing ID to delete");
                id = safeInputInt();

                Product *p = m.findProduct(id);

                if (p)
                {
                    m.removeProduct(p);
                    printStatus("Listing removed",GREEN);
                }
                else
                {
                    printStatus("Listing not found",RED);
                }
                break;
            }
            case 7:
                saveData();
                printStatus("Data saved",GREEN);
                break;

            case 8:
                loadData();
                printStatus("Saved data loaded",GREEN);
                break;
            case 9:
                break;
            default:
                printStatus("Invalid choice",RED);
                break;
            }
        }
        catch (...)
        {
            printStatus("Admin action failed",RED);
        }

    } while (choice != 9);
}

void openUserMenu(User *u)
{
    if (u->getType() == "Buyer")
    {
        buyerMenu(u);
    }
    else if (u->getType() == "Seller")
    {
        sellerMenu(u);
    }
}

void login()
{
    User *u;
    string un, pw;
    int choice=0;
    do
    {
        try
        {
            printBoxHeader("BUNK MART | CAMPUS RESALE");
            printOption(1,"Log in");
            printOption(2,"Register");
            printOption(3,"Exit");
            if(!adminPassword.empty()) printOption(700,"Admin login");
            printBoxFooter();
            printPrompt("Choice");

            choice = safeInputInt();
            if(!cin) return;

            switch (choice)
            {
            case 1:
                printBoxHeader("LOG IN");
                printPrompt("User ID");
                if(!getline(cin,un)) return;
                u = m.findUser(un);
                if (!u)
                {
                    printStatus("User not found",RED);
                    break;
                }
                printPrompt("Password");
                if(!getline(cin,pw)) return;
                if (u->getPassword() == pw)
                {
                    printStatus("Logged in",GREEN);
                    openUserMenu(u);
                }
                else
                {
                    printStatus("Wrong password",RED);
                }
                break;

            case 2:
                printBoxHeader("REGISTER");
                printPrompt("User ID");
                if(!getline(cin,un)) return;
                u = m.findUser(un);
                if (u)
                {
                    printStatus("User ID already exists",RED);
                    break;
                }
                registerUser(un);
                break;

            case 3:
                printStatus("Goodbye",GREEN);
                break;

            case 700:
                if(adminPassword.empty())
                {
                    printStatus("Set ADMIN_PASSWORD in .env to enable admin access",YELLOW);
                    break;
                }
                printBoxHeader("ADMIN LOGIN");
                printPrompt("Password");
                if(!getline(cin,pw)) return;
                if(pw==adminPassword) adminMenu();
                else printStatus("Wrong password",RED);
                break;

            default:
                printStatus("Invalid choice",RED);
                break;
            }
        }
        catch (...)
        {
            printStatus("Could not log in",RED);
        }

    } while (choice != 3);

}

int main(int argc,char *argv[])
{
    try
    {
        setupTerminal();
        filesystem::path projectFolder=filesystem::current_path();
        if(argc>0)
        {
            filesystem::path executableFolder=filesystem::absolute(argv[0]).lexically_normal().parent_path();
            if(executableFolder.filename()=="bin") projectFolder=executableFolder.parent_path();
        }
        dataFolder=projectFolder/"data";
        filesystem::create_directories(dataFolder);
        adminPassword=loadAdminPassword(projectFolder/".env");
        loadData();
        login();
        saveData();
    }
    catch (const exception &error)
    {
        cerr<<"Error: "<<error.what()<<endl;
        return 1;
    }

    return 0;
}
