# 3-minute demonstration guide

1. Open the Overview page. Point out the 3,800 W demand against the 3,000 W configured capacity.
2. Open **Load control** and confirm **Auto** mode. Run the load-shedding algorithm.
3. Explain that the algorithm sorts active non-essential appliances by priority (lowest priority first) and, for a tie, by wattage (largest first). It switches off the water heater and leaves the refrigerator and lights untouched.
4. Return to Overview. Show the new 2,300 W demand and the available 700 W headroom.
5. Open **Appliances**. Toggle the television or AC to show the change is processed by C++ and a fresh page is rendered.
6. Open **Load control**, simulate 2 hours, then visit **Analytics** to show estimated kWh and peak demand.
7. Open **Reports** and download both the text and CSV reports.

## Questions the group should be ready to answer

- Why use a vector? The appliance list can grow or shrink at runtime.
- What is priority? It determines which active loads can be shed first.
- Why protect essential appliances? The automatic strategy avoids switching off essential loads.
- How is energy estimated? Multiply active power in watts by simulated time in hours, then divide watt-hours by 1,000 to get kWh.
- What runs in C++? The HTTP server, state validation, appliance operations, calculations, load-shedding algorithm, SVG chart generation and report generation.
- What do HTML and CSS do? HTML structures the controls and output; CSS styles the dashboard. There is no client-side JavaScript.
