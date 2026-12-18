# Online Shopping Cart & Product Management (C++)

A menu-driven C++ program that manages a product catalog and a customer's shopping cart.
It also has an optional web storefront (`public/index.html`) served by the same program.

## Files

| File | What it is |
|------|------------|
| `main.cpp` | The whole program: data structures, algorithms, console menu, web API |
| `httplib.h` | cpp-httplib, a single-header web server library (do not edit) |
| `public/index.html` | The web storefront (HTML + CSS + JavaScript in one file) |
| `build.bat` | One-click build and run on Windows |

## Build and run

**Windows (MinGW g++):** double-click `build.bat`, or in a terminal inside this folder:

```
g++ -std=c++17 -D_WIN32_WINNT=0x0A00 main.cpp -o shop.exe -lws2_32
shop.exe
```

**Linux / macOS:**

```
g++ -std=c++17 main.cpp -o shop -pthread
./shop
```

Always start the program **from this folder**, so it can find the `public` folder.
You need g++ 9 or newer (C++17) and Windows 10 or newer.

**Server only (no menu):** `./shop --web` starts the storefront straight away.
It listens on port 8080, or on the port in the `PORT` environment variable if set.

## Hosting it online (free, Render)

`Dockerfile` and `render.yaml` build and run the server in a container.
On render.com: New > Blueprint (or Web Service), pick this GitHub repo, keep the free plan.
The free plan sleeps after 15 minutes without visits, so the first visit after that takes about a minute.
All visitors share one cart, since data lives in memory.

## Using it

The console menu:

```
1. View all products
2. Search product by ID   (Binary Search)
3. Search product by name (Linear Search)
4. Sort products by price (Merge Sort)
5. Add product to cart
6. View cart and total cost
7. Start web storefront (http://localhost:8080)
0. Exit
```

Choose **7**, then open <http://localhost:8080> in a browser to use the storefront.
Press `Ctrl+C` in the console to stop the server.

## Web API (used by the storefront)

| Method | Path | Returns |
|--------|------|---------|
| GET | `/api/products?search=<text>&sort=price` | `[{id, name, price, stock}]` |
| GET | `/api/cart` | `{items: [{productId, name, quantity, lineTotal}], total}` |
| POST | `/api/cart?productId=<id>&quantity=<qty>` | `{message}` or `{error}` |
| POST | `/api/checkout` | Empties the cart (sold stock stays deducted) |

Search rule: if the search text is only digits it is treated as an ID (Binary Search),
otherwise it is a name (case-insensitive Linear Search).

## Notes for the demo

- Product photos load from Unsplash. If there is no internet, every image switches to a
  built-in SVG placeholder (`FALLBACK_IMG` in `index.html`), so the page never breaks offline.
- The promo code `SAVE10` (10% off) and the 8% tax toggle are a frontend preview only;
  the C++ cart total is the subtotal.
- Data lives in memory only. Restarting the program resets stock and the cart.
