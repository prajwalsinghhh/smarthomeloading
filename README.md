# Smart Home Load-Shedding Group Project

This repository contains two separately runnable versions of the same college project.

## Repository layout

- `console-version/` — standalone C++17 console application.
- `web-dashboard/` — C++17 HTTP server and HTML/CSS dashboard. The browser sends normal HTML form requests; the application logic remains in C++.

These are two separate builds. Do not compile the `.cpp` files from both folders together.

## Run the console version (macOS/Linux)

```bash
cd console-version
chmod +x run_mac_linux.sh
./run_mac_linux.sh
```

## Run the web dashboard locally (macOS/Linux)

```bash
cd web-dashboard
chmod +x run_mac_linux.sh
./run_mac_linux.sh
```

Then open `http://localhost:8080` in a browser.

## Deploy the web dashboard on Vercel

Import this repository into Vercel and set the project's **Root Directory** to `web-dashboard`.
The Vercel project should build the `Dockerfile.vercel` located in that directory. The console version remains in the same Git repository but is not part of the Vercel deployment.

Check `web-dashboard/README.md` and `web-dashboard/DEMO_GUIDE.md` for details.
