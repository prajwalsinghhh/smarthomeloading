# Gridwise — Smart Home Load-Shedding Simulator

A browser-based presentation layer for the college C++ project. **All application behaviour and calculations run in C++17.** The page is rendered by the C++ HTTP server as HTML; CSS is used for visual styling. There is no JavaScript, React, Node.js, Python, or frontend framework.

## Features

- Household overview with demand, capacity, active-device and energy metrics
- Add, remove and switch household appliances on/off
- Essential, medium and low priority levels
- Automatic priority-based load shedding; essential loads are protected
- Manual mode and configurable power capacity
- Simulated runtime and estimated energy consumption (W × hours)
- Demand history chart rendered as SVG by C++
- Downloadable text and CSV reports
- Responsive dark dashboard, with no JavaScript
- Stateless form submissions: each HTML form carries the simulation state, so the demo does not depend on container memory surviving between requests

## Run locally on macOS or Linux

Requirements: a C++17 compiler (Apple Command Line Tools on macOS, or `g++` on Linux).

```bash
chmod +x run_mac_linux.sh
./run_mac_linux.sh
```

Open <http://localhost:8080>.

The script compiles the C++ source files and starts the HTTP server. To use another local port:

```bash
PORT=9000 ./run_mac_linux.sh
```

Health check:

```bash
curl http://localhost:8080/healthz
```

## Run with Docker locally

```bash
docker build -f Dockerfile.vercel -t gridwise .
docker run --rm -p 8080:80 gridwise
```

Open <http://localhost:8080>.

## Deploy to Vercel

This project uses Vercel's container deployment path. Vercel's current container documentation says that a root-level `Dockerfile.vercel` is detected, built into an OCI image, and routed as a container-backed function. The runtime is currently documented as beta, so confirm that Container Runtime is enabled for your Vercel account/project before relying on it for a graded live demo.

1. Create a GitHub repository and upload the **contents** of this folder (not the parent folder) so `Dockerfile.vercel` is at the repository root.
2. In Vercel, choose **Add New → Project** and import that GitHub repository.
3. Keep the project root as `/` (the repository root). Do not select a Node.js framework preset; allow Vercel to detect the container file, or select the Container framework preset if prompted.
4. Deploy. The container listens on port 80 by default and also respects the `PORT` environment variable.
5. Open the deployment URL and test the full demo: toggle devices, use Auto mode, simulate hours, and download a report.

You can also deploy with the Vercel CLI after linking the project:

```bash
npm i -g vercel
vercel link
vercel deploy
```

The `npm` command above installs the Vercel deployment CLI only; it is not part of the website or runtime. The deployed application itself is C++.

## Demo scenario

Initial household:

| Appliance | Power | Priority | Initial state |
|---|---:|---|---|
| Refrigerator | 500 W | Essential | ON |
| Air Conditioner | 1,500 W | Medium | ON |
| Television | 200 W | Low | ON |
| Water Heater | 1,500 W | Low | ON |
| Lights | 100 W | Essential | ON |

Capacity is 3,000 W, so the initial demand is 3,800 W. Running automatic load shedding turns off the highest-wattage low-priority appliance (the water heater), reducing demand to 2,300 W. Essential appliances are not automatically switched off.

## Important project notes

- This is a software simulation, not a physical smart-home controller. No real electrical devices are connected.
- Energy is estimated as `current active watts × simulated hours`; it is not a utility-meter reading.
- The application intentionally carries state in hidden form fields so the Vercel container can be treated as stateless. This is appropriate for a classroom demonstration, not as a trusted production control system. Do not use it to operate real electrical equipment.
- No database is configured. A fresh browser visit starts the demo scenario again. Downloaded reports are generated on request.
- The server uses POSIX sockets and is designed for the Linux container used by Vercel; local macOS/Linux builds are supported.
