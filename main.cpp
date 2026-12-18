// =====================================================================
//  Online Shopping Cart & Product Management  (C++17)
//
//  Data structures used:
//    - std::vector<Product>   : the product catalog (kept sorted by ID)
//    - std::vector<CartItem>  : the customer's shopping cart
//
//  Algorithms used:
//    - Binary Search  : find a product by ID          O(log n)
//    - Linear Search  : find products by name         O(n * m)
//    - Merge Sort     : sort products by price        O(n log n)
//
//  Two ways to use the program:
//    1. A text menu in the console (options 1-6)
//    2. A web storefront (option 7) served by cpp-httplib on
//       http://localhost:8080  (the page lives in public/index.html)
// =====================================================================

#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include "httplib.h"

using namespace std;

// ---------------------------------------------------------------------
// 1. DATA STRUCTURES
// ---------------------------------------------------------------------

// One product in the store
struct Product {
    int id;
    string name;
    double price;
    int stock;
};

// One line in the shopping cart
struct CartItem {
    int productId;
    string name;
    int quantity;
    double unitPrice;
};

// The catalog. It MUST stay sorted by id so Binary Search works.
vector<Product> catalog = {
    {101, "Mechanical Keyboard", 79.99, 10},
    {102, "Wireless Mouse",      24.50, 25},
    {103, "USB-C Hub",           34.00, 15},
    {104, "Laptop Stand",        45.99,  8},
    {105, "Noise-Cancel Headphones", 129.00, 6},
    {106, "Webcam HD 1080p",     59.90, 12},
    {107, "Gaming Mouse Pad",    14.99, 30},
    {108, "Smart Watch",        199.00,  5}
};

// The customer's cart
vector<CartItem> cart;

// ---------------------------------------------------------------------
// 2. ALGORITHMS
// ---------------------------------------------------------------------

// Binary Search: returns the index of the product with this id, or -1.
// Works because catalog is sorted by id. Halves the range each step.
int binarySearchById(int id) {
    int low = 0, high = (int)catalog.size() - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (catalog[mid].id == id) return mid;      // found it
        if (catalog[mid].id < id) low = mid + 1;    // search right half
        else high = mid - 1;                        // search left half
    }
    return -1;                                      // not found
}

// Helper: turn a string into lowercase (so search ignores case)
string toLower(string s) {
    for (char &c : s) c = (char)tolower((unsigned char)c);
    return s;
}

// Linear Search: check every product, keep those whose name contains the text.
vector<Product> linearSearchByName(const string &text) {
    vector<Product> result;
    string key = toLower(text);
    for (const Product &p : catalog) {
        if (toLower(p.name).find(key) != string::npos)
            result.push_back(p);
    }
    return result;
}

// Merge Sort step: merge two sorted halves list[left..mid] and list[mid+1..right]
void merge(vector<Product> &list, int left, int mid, int right) {
    vector<Product> leftPart(list.begin() + left, list.begin() + mid + 1);
    vector<Product> rightPart(list.begin() + mid + 1, list.begin() + right + 1);

    int i = 0, j = 0, k = left;
    // Take the cheaper item from the front of either half
    while (i < (int)leftPart.size() && j < (int)rightPart.size()) {
        if (leftPart[i].price <= rightPart[j].price) list[k++] = leftPart[i++];
        else list[k++] = rightPart[j++];
    }
    // Copy whatever is left over
    while (i < (int)leftPart.size()) list[k++] = leftPart[i++];
    while (j < (int)rightPart.size()) list[k++] = rightPart[j++];
}

// Merge Sort: split the list in half, sort each half, then merge them
void mergeSort(vector<Product> &list, int left, int right) {
    if (left >= right) return;          // 0 or 1 item is already sorted
    int mid = left + (right - left) / 2;
    mergeSort(list, left, mid);
    mergeSort(list, mid + 1, right);
    merge(list, left, mid, right);
}

// Helper: is the text a whole number? (used to decide ID search vs name search)
bool isNumber(const string &s) {
    if (s.empty()) return false;
    for (char c : s) if (!isdigit((unsigned char)c)) return false;
    return true;
}

// ---------------------------------------------------------------------
// 3. CART LOGIC
// ---------------------------------------------------------------------

// Add a product to the cart. Stock is reserved (taken off the shelf) right away.
// Returns "" on success, or an error message.
string addToCart(int productId, int quantity) {
    if (quantity <= 0) return "Quantity must be at least 1.";

    int index = binarySearchById(productId);
    if (index == -1) return "Product not found.";

    Product &p = catalog[index];
    if (quantity > p.stock) return "Only " + to_string(p.stock) + " left in stock.";

    p.stock -= quantity;                        // reserve the stock

    // If the product is already in the cart, just increase its quantity
    for (CartItem &item : cart) {
        if (item.productId == productId) {
            item.quantity += quantity;
            return "";
        }
    }
    cart.push_back({p.id, p.name, quantity, p.price});
    return "";
}

// Total cost = sum of (quantity x unit price) for every cart line
double cartTotal() {
    double total = 0;
    for (const CartItem &item : cart) total += item.quantity * item.unitPrice;
    return total;
}

// ---------------------------------------------------------------------
// 4. CONSOLE MENU
// ---------------------------------------------------------------------

void printProducts(const vector<Product> &list) {
    if (list.empty()) { cout << "  No products found.\n"; return; }
    cout << left << setw(6) << "  ID" << setw(26) << "Name"
         << setw(10) << "Price" << "Stock\n";
    for (const Product &p : list) {
        cout << "  " << setw(4) << p.id << setw(26) << p.name
             << "$" << setw(9) << fixed << setprecision(2) << p.price
             << p.stock << "\n";
    }
}

void printCart() {
    if (cart.empty()) { cout << "  Your cart is empty.\n"; return; }
    for (const CartItem &item : cart) {
        cout << "  " << left << setw(26) << item.name << item.quantity << " x $"
             << fixed << setprecision(2) << item.unitPrice
             << " = $" << item.quantity * item.unitPrice << "\n";
    }
    cout << "  TOTAL: $" << fixed << setprecision(2) << cartTotal() << "\n";
}

// Read a whole number from the keyboard (asks again if the input is bad)
int readInt(const string &prompt) {
    int value;
    cout << prompt;
    while (!(cin >> value)) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "  Please enter a number: ";
    }
    return value;
}

// ---------------------------------------------------------------------
// 5. WEB SERVER (JSON API + static page)
// ---------------------------------------------------------------------

// Turn one product into a JSON object string
string productJson(const Product &p) {
    ostringstream out;
    out << "{\"id\":" << p.id << ",\"name\":\"" << p.name << "\",\"price\":"
        << fixed << setprecision(2) << p.price << ",\"stock\":" << p.stock << "}";
    return out.str();
}

void startWebServer() {
    httplib::Server server;

    // Serve index.html and other files from the "public" folder
    server.set_mount_point("/", "./public");

    // GET /api/products?search=<text>&sort=price
    server.Get("/api/products", [](const httplib::Request &req, httplib::Response &res) {
        string search = req.get_param_value("search");
        vector<Product> result;

        if (search.empty()) {
            result = catalog;                                   // everything
        } else if (isNumber(search)) {
            int index = binarySearchById(stoi(search));         // Binary Search
            if (index != -1) result.push_back(catalog[index]);
        } else {
            result = linearSearchByName(search);                // Linear Search
        }

        if (req.get_param_value("sort") == "price")
            mergeSort(result, 0, (int)result.size() - 1);       // Merge Sort

        string json = "[";
        for (size_t i = 0; i < result.size(); i++) {
            if (i > 0) json += ",";
            json += productJson(result[i]);
        }
        json += "]";
        res.set_content(json, "application/json");
    });

    // GET /api/cart  ->  {items:[...], total}
    server.Get("/api/cart", [](const httplib::Request &, httplib::Response &res) {
        ostringstream out;
        out << fixed << setprecision(2) << "{\"items\":[";
        for (size_t i = 0; i < cart.size(); i++) {
            const CartItem &item = cart[i];
            if (i > 0) out << ",";
            out << "{\"productId\":" << item.productId << ",\"name\":\"" << item.name
                << "\",\"quantity\":" << item.quantity
                << ",\"lineTotal\":" << item.quantity * item.unitPrice << "}";
        }
        out << "],\"total\":" << cartTotal() << "}";
        res.set_content(out.str(), "application/json");
    });

    // POST /api/cart?productId=<id>&quantity=<qty>
    server.Post("/api/cart", [](const httplib::Request &req, httplib::Response &res) {
        string idText = req.get_param_value("productId");
        string qtyText = req.get_param_value("quantity");
        if (!isNumber(idText) || !isNumber(qtyText)) {
            res.status = 400;
            res.set_content("{\"error\":\"productId and quantity must be numbers.\"}", "application/json");
            return;
        }
        string error = addToCart(stoi(idText), stoi(qtyText));
        if (!error.empty()) {
            res.status = 400;
            res.set_content("{\"error\":\"" + error + "\"}", "application/json");
        } else {
            res.set_content("{\"message\":\"Added to cart.\"}", "application/json");
        }
    });

    // POST /api/checkout -> empties the cart (stock stays sold/reserved)
    server.Post("/api/checkout", [](const httplib::Request &, httplib::Response &res) {
        cart.clear();
        res.set_content("{\"message\":\"Order placed.\"}", "application/json");
    });

    // Port 8080 on your PC; free hosting sites pass their own port in PORT
    int port = 8080;
    if (const char *envPort = getenv("PORT")) port = atoi(envPort);

    cout << "\n  Storefront running at http://localhost:" << port << "\n"
         << "  (press Ctrl+C to stop the server)\n";
    server.listen("0.0.0.0", port);
}

// ---------------------------------------------------------------------
// 6. MAIN: menu loop
// ---------------------------------------------------------------------

int main(int argc, char *argv[]) {
    // "shop --web" skips the menu and starts the storefront (used when hosting online)
    if (argc > 1 && string(argv[1]) == "--web") {
        startWebServer();
        return 0;
    }

    while (true) {
        cout << "\n===== ONLINE SHOPPING CART =====\n"
             << "  1. View all products\n"
             << "  2. Search product by ID   (Binary Search)\n"
             << "  3. Search product by name (Linear Search)\n"
             << "  4. Sort products by price (Merge Sort)\n"
             << "  5. Add product to cart\n"
             << "  6. View cart and total cost\n"
             << "  7. Start web storefront (http://localhost:8080)\n"
             << "  0. Exit\n";
        int choice = readInt("Enter choice: ");

        if (choice == 1) {
            printProducts(catalog);
        } else if (choice == 2) {
            int index = binarySearchById(readInt("Enter product ID: "));
            if (index == -1) cout << "  Product not found.\n";
            else printProducts({catalog[index]});
        } else if (choice == 3) {
            string text;
            cout << "Enter name (or part of it): ";
            cin.ignore(10000, '\n');
            getline(cin, text);
            printProducts(linearSearchByName(text));
        } else if (choice == 4) {
            vector<Product> sorted = catalog;   // sort a copy, keep catalog sorted by ID
            mergeSort(sorted, 0, (int)sorted.size() - 1);
            printProducts(sorted);
        } else if (choice == 5) {
            int id = readInt("Enter product ID: ");
            int qty = readInt("Enter quantity: ");
            string error = addToCart(id, qty);
            cout << (error.empty() ? "  Added to cart.\n" : "  Error: " + error + "\n");
        } else if (choice == 6) {
            printCart();
        } else if (choice == 7) {
            startWebServer();
        } else if (choice == 0) {
            cout << "Goodbye!\n";
            break;
        } else {
            cout << "  Invalid choice, try again.\n";
        }
    }
    return 0;
}
