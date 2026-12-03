# Suggested live demonstration

The sample home starts in **Manual** mode with a 3000 W capacity:

| Appliance | Power | Priority | Initial state |
|---|---:|---|---|
| Refrigerator | 500 W | Essential | ON |
| Air Conditioner | 1500 W | Medium | ON |
| Television | 200 W | Low | ON |
| Water Heater | 1500 W | Low | ON |
| Lights | 100 W | High | ON |

Initial demand = 3800 W, so the dashboard should report an overload.

## Demo sequence

1. Run the program and point out the 3000 W capacity and 3800 W demand.
2. Choose `7` to enable Automatic mode.
3. The simulator switches OFF the low-priority Water Heater (1500 W).
4. Demand becomes 2300 W, within the 3000 W capacity. The Essential refrigerator remains ON.
5. Choose `8`, enter `2` hours, and explain that the simulator calculates energy in kWh based on the appliances that remain ON.
6. Choose `9` to display the report.
7. Choose `10` to save the report, for example as `smart_home_report.txt`.

## What to explain

- **Peak demand:** the highest demand recorded during the simulation.
- **Load shedding:** automatically turning OFF eligible appliances when demand exceeds capacity.
- **Priority:** Low appliances are considered first, then Medium, then High. Essential appliances are protected.
- **Energy:** kWh is calculated as power in kW multiplied by simulated hours.

This is an educational software simulation. It does not connect to a real meter or control actual home wiring or appliances.
