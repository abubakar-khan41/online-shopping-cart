// =====================================================================
//  Online Shopping Cart & Product Management  (C++17)
//
//  Data structures used:
//    - std::vector<Product>   : the product catalog (kept sorted by ID)
//    - std::vector<CartItem>  : the customer's shopping cart
//    - std::vector<Order>     : placed orders (kept sorted by order number)
//
//  Algorithms used:
//    - Binary Search  : find a product by ID          O(log n)
//    - Binary Search  : track an order by its number  O(log k)
//    - Linear Search  : find products by name         O(n * m)
//    - Merge Sort     : sort products by price, or by stock left  O(n log n)
//
//  Two ways to use the program:
//    1. A text menu in the console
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
#include <ctime>
#include "httplib.h"

using namespace std;

// ---------------------------------------------------------------------
// 1. DATA STRUCTURES
// ---------------------------------------------------------------------

// One product in the store
struct Product {
    int id;
    string name;
    string category;
    double price;       // our price
    double marketPrice; // typical price in other shops (to show the saving)
    int stock;      // units left on the shelf
    int sold;       // units sold in placed orders
};

// One line in the shopping cart (also used for the lines of an order)
struct CartItem {
    int productId;
    string name;
    int quantity;
    double unitPrice;
};

// One placed order. Its tracking ID is "ORD-" + number (e.g. ORD-1001).
struct Order {
    int number;
    vector<CartItem> items;
    double total;
    time_t placedAt;    // when the order was placed (seconds)
};

// Stock at or below this number counts as "low" and should be restocked
const int LOW_STOCK = 5;

// The catalog. It MUST stay sorted by id so Binary Search works.
vector<Product> catalog = {
    //  id   name                        category          price   market  stock sold
    {101, "Mechanical Keyboard",      "Peripherals",     49.99,   69.99,  10, 0},
    {102, "Wireless Mouse",           "Peripherals",     14.99,   24.99,  25, 0},
    {103, "USB-C Hub",                "Accessories",     21.99,   34.99,  15, 0},
    {104, "Laptop Stand",             "Accessories",     22.99,   32.99,   8, 0},
    {105, "Noise-Cancel Headphones",  "Audio & Video",   74.99,   99.99,   6, 0},
    {106, "Webcam HD 1080p",          "Audio & Video",   32.99,   49.99,  12, 0},
    {107, "Gaming Mouse Pad",         "Accessories",      8.99,   14.99,  30, 0},
    {108, "Smart Watch",              "Wearables",       99.00,  149.00,   5, 0},
    {109, "27-inch Monitor",          "Displays",       139.00,  179.99,   7, 0},
    {110, "Portable Monitor 15.6",    "Displays",        84.99,  119.99,   4, 0},
    {111, "Bluetooth Speaker",        "Audio & Video",   24.99,   39.99,  18, 0},
    {112, "USB Microphone",           "Audio & Video",   39.99,   59.99,   9, 0},
    {113, "Fitness Band",             "Wearables",       26.99,   39.99,  14, 0},
    {114, "Wireless Earbuds",         "Audio & Video",   29.99,   49.99,  11, 0},
    {115, "External SSD 1TB",         "Storage",         64.99,   89.99,   6, 0},
    {116, "USB Flash Drive 64GB",     "Storage",          6.49,    9.99,  40, 0},
    {117, "MicroSD Card 128GB",       "Storage",         10.99,   15.99,  22, 0},
    {118, "Ergonomic Keyboard",       "Peripherals",     42.99,   59.99,   3, 0},
    {119, "Graphics Drawing Tablet",  "Peripherals",     39.99,   59.99,   5, 0},
    {120, "Laptop Backpack",          "Accessories",     24.99,   39.99,  16, 0},
    {121, "Power Bank 20000mAh",      "Accessories",     24.99,   39.99,  20, 0},
    {122, "Fast Charger 65W",         "Accessories",     21.99,   35.99,  24, 0},
    {123, "Gaming Controller",        "Gaming",          39.99,   59.99,  10, 0},
    {124, "Gaming Headset",           "Gaming",          29.99,   49.99,   2, 0},
};

// The customer's cart
vector<CartItem> cart;

// All placed orders. New orders get the next number, so the list stays sorted.
vector<Order> orders;
int nextOrderNumber = 1001;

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

// Binary Search on orders: returns the index of the order with this number, or -1.
// Works because orders are added in increasing number order.
int binarySearchOrder(int number) {
    int low = 0, high = (int)orders.size() - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (orders[mid].number == number) return mid;
        if (orders[mid].number < number) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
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

// Compare two products by the chosen key ("price" or "stock")
bool comesFirst(const Product &a, const Product &b, const string &key) {
    if (key == "stock") return a.stock <= b.stock;
    return a.price <= b.price;
}

// Merge Sort step: merge two sorted halves list[left..mid] and list[mid+1..right]
void merge(vector<Product> &list, int left, int mid, int right, const string &key) {
    vector<Product> leftPart(list.begin() + left, list.begin() + mid + 1);
    vector<Product> rightPart(list.begin() + mid + 1, list.begin() + right + 1);

    int i = 0, j = 0, k = left;
    // Take the smaller item from the front of either half
    while (i < (int)leftPart.size() && j < (int)rightPart.size()) {
        if (comesFirst(leftPart[i], rightPart[j], key)) list[k++] = leftPart[i++];
        else list[k++] = rightPart[j++];
    }
    // Copy whatever is left over
    while (i < (int)leftPart.size()) list[k++] = leftPart[i++];
    while (j < (int)rightPart.size()) list[k++] = rightPart[j++];
}

// Merge Sort: split the list in half, sort each half, then merge them.
// key = "price" (cheapest first) or "stock" (least stock first)
void mergeSort(vector<Product> &list, int left, int right, const string &key = "price") {
    if (left >= right) return;          // 0 or 1 item is already sorted
    int mid = left + (right - left) / 2;
    mergeSort(list, left, mid, key);
    mergeSort(list, mid + 1, right, key);
    merge(list, left, mid, right, key);
}

// Helper: is the text a whole number? (used to decide ID search vs name search)
bool isNumber(const string &s) {
    if (s.empty()) return false;
    for (char c : s) if (!isdigit((unsigned char)c)) return false;
    return true;
}

// ---------------------------------------------------------------------
// 3. CART, ORDER AND STOCK LOGIC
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

// Turn the cart into an order: count the sold units, save the order,
// empty the cart. Returns the new order number, or -1 if the cart is empty.
int placeOrder() {
    if (cart.empty()) return -1;
    for (const CartItem &item : cart)
        catalog[binarySearchById(item.productId)].sold += item.quantity;

    orders.push_back({nextOrderNumber, cart, cartTotal(), time(nullptr)});
    cart.clear();
    return nextOrderNumber++;
}

// Delivery status from the time since the order was placed.
// (Sped up for the demo: each step takes one minute.)
string orderStatus(const Order &o) {
    long minutes = (long)difftime(time(nullptr), o.placedAt) / 60;
    if (minutes < 1) return "Placed";
    if (minutes < 2) return "Packed";
    if (minutes < 3) return "Shipped";
    return "Delivered";
}

// Tracking ID text, e.g. 1001 -> "ORD-1001"
string trackingId(int number) {
    return "ORD-" + to_string(number);
}

// Read "ORD-1001" or "1001" and return 1001 (or -1 if it is not valid)
int parseTrackingId(string text) {
    text = toLower(text);
    if (text.rfind("ord-", 0) == 0) text = text.substr(4);
    return isNumber(text) ? stoi(text) : -1;
}

// Restock: put more units of a product back on the shelf.
// Returns "" on success, or an error message.
string restock(int productId, int quantity) {
    if (quantity <= 0) return "Quantity must be at least 1.";
    int index = binarySearchById(productId);
    if (index == -1) return "Product not found.";
    catalog[index].stock += quantity;
    return "";
}

// ---------------------------------------------------------------------
// 4. CONSOLE MENU
// ---------------------------------------------------------------------

void printProducts(const vector<Product> &list) {
    if (list.empty()) { cout << "  No products found.\n"; return; }
    cout << left << setw(6) << "  ID" << setw(26) << "Name" << setw(15) << "Category"
         << setw(10) << "Price" << setw(10) << "Market" << setw(7) << "Stock" << "Sold\n";
    for (const Product &p : list) {
        cout << "  " << setw(4) << p.id << setw(26) << p.name << setw(15) << p.category
             << "$" << setw(9) << fixed << setprecision(2) << p.price
             << "$" << setw(9) << p.marketPrice
             << setw(7) << p.stock << p.sold
             << (p.stock <= LOW_STOCK ? "   <- LOW, restock" : "") << "\n";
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

void printOrder(const Order &o) {
    cout << "  " << trackingId(o.number) << "  status: " << orderStatus(o)
         << "  total: $" << fixed << setprecision(2) << o.total << "\n";
    for (const CartItem &item : o.items)
        cout << "      " << item.quantity << " x " << item.name << "\n";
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
    out << "{\"id\":" << p.id << ",\"name\":\"" << p.name << "\",\"category\":\"" << p.category
        << "\",\"price\":" << fixed << setprecision(2) << p.price
        << ",\"marketPrice\":" << p.marketPrice
        << ",\"stock\":" << p.stock << ",\"sold\":" << p.sold << "}";
    return out.str();
}

// Turn a list of products into a JSON array string
string productListJson(const vector<Product> &list) {
    string json = "[";
    for (size_t i = 0; i < list.size(); i++) {
        if (i > 0) json += ",";
        json += productJson(list[i]);
    }
    return json + "]";
}

// Turn a list of cart lines into a JSON array string
string itemsJson(const vector<CartItem> &items) {
    ostringstream out;
    out << fixed << setprecision(2) << "[";
    for (size_t i = 0; i < items.size(); i++) {
        const CartItem &item = items[i];
        if (i > 0) out << ",";
        out << "{\"productId\":" << item.productId << ",\"name\":\"" << item.name
            << "\",\"quantity\":" << item.quantity
            << ",\"lineTotal\":" << item.quantity * item.unitPrice << "}";
    }
    out << "]";
    return out.str();
}

// Turn one order into a JSON object string
string orderJson(const Order &o) {
    ostringstream out;
    out << fixed << setprecision(2)
        << "{\"orderId\":\"" << trackingId(o.number) << "\",\"status\":\"" << orderStatus(o)
        << "\",\"placedAt\":" << (long long)o.placedAt << ",\"total\":" << o.total
        << ",\"items\":" << itemsJson(o.items) << "}";
    return out.str();
}

// Send an error message as JSON with HTTP status 400 (or the given code)
void sendError(httplib::Response &res, const string &message, int code = 400) {
    res.status = code;
    res.set_content("{\"error\":\"" + message + "\"}", "application/json");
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
            mergeSort(result, 0, (int)result.size() - 1, "price");  // Merge Sort

        res.set_content(productListJson(result), "application/json");
    });

    // GET /api/inventory -> all products, least stock first (Merge Sort by stock)
    server.Get("/api/inventory", [](const httplib::Request &, httplib::Response &res) {
        vector<Product> list = catalog;
        mergeSort(list, 0, (int)list.size() - 1, "stock");
        res.set_content(productListJson(list), "application/json");
    });

    // POST /api/restock?productId=<id>&quantity=<qty>
    server.Post("/api/restock", [](const httplib::Request &req, httplib::Response &res) {
        string idText = req.get_param_value("productId");
        string qtyText = req.get_param_value("quantity");
        if (!isNumber(idText) || !isNumber(qtyText))
            return sendError(res, "productId and quantity must be numbers.");
        string error = restock(stoi(idText), stoi(qtyText));
        if (!error.empty()) return sendError(res, error);
        res.set_content("{\"message\":\"Restocked.\"}", "application/json");
    });

    // GET /api/cart  ->  {items:[...], total}
    server.Get("/api/cart", [](const httplib::Request &, httplib::Response &res) {
        ostringstream out;
        out << fixed << setprecision(2)
            << "{\"items\":" << itemsJson(cart) << ",\"total\":" << cartTotal() << "}";
        res.set_content(out.str(), "application/json");
    });

    // POST /api/cart?productId=<id>&quantity=<qty>
    server.Post("/api/cart", [](const httplib::Request &req, httplib::Response &res) {
        string idText = req.get_param_value("productId");
        string qtyText = req.get_param_value("quantity");
        if (!isNumber(idText) || !isNumber(qtyText))
            return sendError(res, "productId and quantity must be numbers.");
        string error = addToCart(stoi(idText), stoi(qtyText));
        if (!error.empty()) return sendError(res, error);
        res.set_content("{\"message\":\"Added to cart.\"}", "application/json");
    });

    // POST /api/checkout -> turns the cart into an order with a tracking ID
    server.Post("/api/checkout", [](const httplib::Request &, httplib::Response &res) {
        int number = placeOrder();
        if (number == -1) return sendError(res, "Your cart is empty.");
        res.set_content(orderJson(orders.back()), "application/json");
    });

    // GET /api/orders            -> all orders, newest first
    // GET /api/orders?id=ORD-1001 -> one order (Binary Search by number)
    server.Get("/api/orders", [](const httplib::Request &req, httplib::Response &res) {
        string id = req.get_param_value("id");
        if (!id.empty()) {
            int index = binarySearchOrder(parseTrackingId(id));
            if (index == -1) return sendError(res, "No order found with that tracking ID.", 404);
            res.set_content(orderJson(orders[index]), "application/json");
            return;
        }
        string json = "[";
        for (int i = (int)orders.size() - 1; i >= 0; i--) {
            if (json.size() > 1) json += ",";
            json += orderJson(orders[i]);
        }
        res.set_content(json + "]", "application/json");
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
             << "  8. Checkout (place order, get tracking ID)\n"
             << "  9. Track an order       (Binary Search)\n"
             << " 10. View all orders\n"
             << " 11. Stock report, least stock first (Merge Sort)\n"
             << " 12. Restock a product\n"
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
            mergeSort(sorted, 0, (int)sorted.size() - 1, "price");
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
        } else if (choice == 8) {
            int number = placeOrder();
            if (number == -1) cout << "  Your cart is empty.\n";
            else cout << "  Order placed! Your tracking ID is " << trackingId(number) << "\n";
        } else if (choice == 9) {
            string text;
            cout << "Enter tracking ID (e.g. ORD-1001): ";
            cin >> text;
            int index = binarySearchOrder(parseTrackingId(text));
            if (index == -1) cout << "  No order found with that tracking ID.\n";
            else printOrder(orders[index]);
        } else if (choice == 10) {
            if (orders.empty()) cout << "  No orders yet.\n";
            for (const Order &o : orders) printOrder(o);
        } else if (choice == 11) {
            vector<Product> sorted = catalog;
            mergeSort(sorted, 0, (int)sorted.size() - 1, "stock");
            printProducts(sorted);
        } else if (choice == 12) {
            int id = readInt("Enter product ID: ");
            int qty = readInt("Units to add: ");
            string error = restock(id, qty);
            cout << (error.empty() ? "  Restocked.\n" : "  Error: " + error + "\n");
        } else if (choice == 0) {
            cout << "Goodbye!\n";
            break;
        } else {
            cout << "  Invalid choice, try again.\n";
        }
    }
    return 0;
}
