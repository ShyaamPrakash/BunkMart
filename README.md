# Bunk Mart

if you're moving out of the hostel and have a calculator you don't need anymore, list it on Bunk Mart. add a pickup spot and the last day someone can collect it. it's a c++ terminal app and the closest pickup dates show up first.

## run it

open powershell in the project folder. you'll need g++ with c++17 support.

```powershell
New-Item -ItemType Directory -Force bin | Out-Null
g++ -std=c++17 -Wall -Wextra -Wpedantic -static src/mainfile.cpp src/product.cpp src/user.cpp -o bin/app.exe
.\bin\app.exe
```

the app saves accounts, listings, transactions and messages in `data/` when you exit. it creates the folder and files if you start fresh. you can also open `bin/app.exe` directly.

the menus use colour when the terminal supports it. redirected output is plain text. set `NO_COLOR=1` to get plain text in the terminal too.

## try a pickup

1. register two accounts with made-up details, one buyer and one seller. the app saves account passwords in `data/users.txt`.
2. as the seller, post a calculator. try your hostel desk as the pickup spot and pick a date a few days out in `YYYY-MM-DD` format.
3. log in as the buyer, add some demo balance and choose Browse listings. check the pickup spot, message the seller if you have a question, then buy the calculator.
4. exit from the main menu and open the app again. log in as the buyer and pick the calculator under Order history and reviews to leave a review. you can read it from the seller menu.

listings stay available through their pickup date, based on your computer's local date. older listings with no deadline say "Ask seller" and show up after the dated ones. you can give them a date under Edit listing.

## admin login

you can use the buyer and seller menus right away. if you want the admin menu and there's no `.env` in the project folder yet, copy the example file.

```powershell
Copy-Item .env.example .env
```

put your admin password after `ADMIN_PASSWORD=`, then run the app and choose 700 from the main menu.

## where the code is

- `src/mainfile.cpp` has login, menus and file storage.
- `src/user.cpp` and `src/user.h` have the buyer and seller profiles.
- `src/product.cpp` and `src/product.h` have listings, purchases, reviews and messages.
- `src/ui.h` has terminal input and display.
