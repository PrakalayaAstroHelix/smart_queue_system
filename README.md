# Smart Priority Queue System

A web-based smart queue management system built using:

* C backend server (Winsock)
* HTML frontend
* CSS styling

## Features

* Emergency queue handling
* Priority-based scheduling
* Estimated waiting times
* Local HTTP server
* Queue management interface

## Technologies Used

* C
* Winsock
* HTML
* CSS

## Project Structure

SMART_QUEUE_WEB/
│
├── index.html
├── style.css
├── server.c
├── README.md
└── .gitignore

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

## Future Improvements

* Database integration
* Login system
* Better scheduling algorithms
* Real-time queue updates
* Public deployment

## Author

PrakalayaAstroHelix
