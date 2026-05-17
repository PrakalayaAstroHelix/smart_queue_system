# Smart Priority Queue System

A web-based smart queue management system built using:

* C backend server (Winsock)
* HTML frontend
* CSS styling

---

## Live Demo

https://prakalayaastrohelix.github.io/smart_queue_system/

---

## Demo GIF

![Demo](assets/demo.gif)

---

## Screenshots

### Homepage

![Homepage](assets/homepage.png)

---

### Emergency Queue

![Emergency Queue](assets/emergency%20queue.png)

---

### Regular Queue

![Regular Queue](assets/regular%20queue.png)

---

## Features

* Emergency queue handling
* Priority-based scheduling
* Estimated waiting times
* Local HTTP server
* Queue management interface

---

## Technologies Used

* C
* Winsock
* HTML
* CSS

---

## Project Structure

SMART_QUEUE_WEB/

├── assets/

│ ├── homepage.png

│ ├── emergency queue.png

│ ├── regular queue.png

│ └── demo.gif

├── index.html

├── style.css

├── server.c

├── README.md

└── .gitignore

---

## Run Locally

Compile:

```bash
gcc server.c -o server.exe -lws2_32
```

Run:

```bash
.\server.exe
```

Open browser:

```text
http://127.0.0.1:8080
```

---

## Future Improvements

* Database integration
* Login system
* Better scheduling algorithms
* Real-time queue updates
* Public backend deployment

---

## Author

PrakalayaAstroHelix
