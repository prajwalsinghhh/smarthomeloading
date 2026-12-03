#include "HtmlRenderer.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace {
std::string escapeHtml(const std::string& value) {
    std::string out;
    for (char c : value) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c;
        }
    }
    return out;
}

std::string priorityName(int priority) {
    if (priority == 1) return "Essential";
    if (priority == 2) return "Medium";
    return "Low";
}

std::string priorityClass(int priority) {
    if (priority == 1) return "essential";
    if (priority == 2) return "medium";
    return "low";
}

void hiddenState(std::ostringstream& out, const HomeState& state, const std::string& page) {
    out << "<input type='hidden' name='capacity' value='" << state.capacityWatts << "'>"
        << "<input type='hidden' name='mode' value='" << (state.automaticMode ? "AUTO" : "MANUAL") << "'>"
        << "<input type='hidden' name='elapsed' value='" << std::setprecision(12) << state.elapsedHours << "'>"
        << "<input type='hidden' name='energy_wh' value='" << std::setprecision(12) << state.energyWh << "'>"
        << "<input type='hidden' name='peak' value='" << state.peakWatts << "'>"
        << "<input type='hidden' name='total_shed' value='" << state.totalShed << "'>"
        << "<input type='hidden' name='next_id' value='" << state.nextId << "'>"
        << "<input type='hidden' name='page' value='" << escapeHtml(page) << "'>"
        << "<input type='hidden' name='device_count' value='" << state.appliances.size() << "'>";
    for (std::size_t i = 0; i < state.appliances.size(); ++i) {
        const auto& a = state.appliances[i];
        const std::string p = "d" + std::to_string(i) + "_";
        out << "<input type='hidden' name='" << p << "id' value='" << a.id << "'>"
            << "<input type='hidden' name='" << p << "name' value='" << escapeHtml(a.name) << "'>"
            << "<input type='hidden' name='" << p << "watts' value='" << a.watts << "'>"
            << "<input type='hidden' name='" << p << "priority' value='" << a.priority << "'>"
            << "<input type='hidden' name='" << p << "on' value='" << (a.on ? 1 : 0) << "'>";
    }
    out << "<input type='hidden' name='history_count' value='" << state.history.size() << "'>";
    for (std::size_t i = 0; i < state.history.size(); ++i)
        out << "<input type='hidden' name='h" << i << "' value='" << state.history[i] << "'>";
    out << "<input type='hidden' name='event_count' value='" << state.events.size() << "'>";
    for (std::size_t i = 0; i < state.events.size(); ++i)
        out << "<input type='hidden' name='e" << i << "' value='" << escapeHtml(state.events[i]) << "'>";
}

void formStart(std::ostringstream& out, const HomeState& state, const std::string& page, const std::string& action) {
    out << "<form method='post' action='/' class='inline-form'>";
    hiddenState(out, state, page);
    out << "<input type='hidden' name='action' value='" << action << "'>";
}

std::string chartSvg(const HomeState& state) {
    const int width = 680, height = 210, left = 42, right = 14, top = 16, bottom = 30;
    const int plotW = width - left - right, plotH = height - top - bottom;
    const int maxValue = std::max(1000, *std::max_element(state.history.begin(), state.history.end()));
    std::ostringstream out;
    out << "<svg class='chart' viewBox='0 0 " << width << " " << height << "' role='img' aria-label='Household power demand history'>";
    for (int i = 0; i <= 3; ++i) {
        const int y = top + (plotH * i / 3);
        const int label = maxValue - (maxValue * i / 3);
        out << "<line x1='" << left << "' y1='" << y << "' x2='" << (width-right) << "' y2='" << y << "' class='gridline'/>"
            << "<text x='" << (left-8) << "' y='" << (y+4) << "' text-anchor='end' class='axis-label'>" << label/1000.0 << "k</text>";
    }
    std::ostringstream points;
    const auto& values = state.history;
    for (std::size_t i = 0; i < values.size(); ++i) {
        const double x = left + (values.size() == 1 ? plotW/2.0 : (plotW * i / static_cast<double>(values.size()-1)));
        const double y = top + plotH - (std::min(values[i], maxValue) / static_cast<double>(maxValue)) * plotH;
        if (i) points << ' ';
        points << x << ',' << y;
        out << "<circle cx='" << x << "' cy='" << y << "' r='4' class='chart-dot'/>";
    }
    out << "<polyline points='" << points.str() << "' class='chart-line' fill='none'/>"
        << "<text x='" << left << "' y='" << (height-6) << "' class='axis-label'>Earlier</text>"
        << "<text x='" << (width-right) << "' y='" << (height-6) << "' text-anchor='end' class='axis-label'>Latest</text>"
        << "</svg>";
    return out.str();
}

std::string applianceIcon(const std::string& name) {
    if (name.find("Fridge") != std::string::npos || name.find("Refrigerator") != std::string::npos) return "❄";
    if (name.find("Air") != std::string::npos || name.find("AC") != std::string::npos) return "◉";
    if (name.find("Light") != std::string::npos) return "☼";
    if (name.find("TV") != std::string::npos || name.find("Television") != std::string::npos) return "▣";
    if (name.find("Heater") != std::string::npos) return "♨";
    if (name.find("Washer") != std::string::npos || name.find("Washing") != std::string::npos) return "◌";
    return "⌁";
}

std::string applianceCards(const HomeState& state) {
    std::ostringstream out;
    for (const auto& a : state.appliances) {
        out << "<article class='appliance-card'><div class='appliance-top'><div class='appliance-icon'>" << applianceIcon(a.name)
            << "</div><span class='status " << (a.on ? "on" : "off") << "'><i></i>" << (a.on ? "ONLINE" : "OFFLINE")
            << "</span></div><div class='appliance-name'>" << escapeHtml(a.name) << "</div><div class='appliance-power'>"
            << a.watts << " <span>W</span></div><div class='appliance-bottom'><span class='priority-tag " << priorityClass(a.priority)
            << "'>" << priorityName(a.priority) << " priority</span>";
        formStart(out, state, "appliances", "toggle");
        out << "<input type='hidden' name='id' value='" << a.id << "'><button class='switch " << (a.on ? "active" : "")
            << "' type='submit' aria-label='Toggle " << escapeHtml(a.name) << "'><span></span></button></form></div>";
        formStart(out, state, "appliances", "remove");
        out << "<input type='hidden' name='id' value='" << a.id << "'><button class='remove-link' type='submit'>Remove</button></form></article>";
    }
    return out.str();
}

std::string eventsHtml(const HomeState& state) {
    std::ostringstream out;
    for (auto it = state.events.rbegin(); it != state.events.rend(); ++it)
        out << "<div class='event-row'><span class='event-dot'></span><p>" << escapeHtml(*it) << "</p></div>";
    if (state.events.empty()) out << "<p class='muted'>No events recorded yet.</p>";
    return out.str();
}

std::string pageTitle(const std::string& page) {
    if (page == "appliances") return "Appliance control";
    if (page == "control") return "Load control";
    if (page == "analytics") return "Energy analytics";
    if (page == "reports") return "Simulation reports";
    return "Household overview";
}

std::string navItem(const HomeState& state, const std::string& page, const std::string& current,
                    const std::string& icon, const std::string& label) {
    std::ostringstream out;
    formStart(out, state, page, "navigate");
    out << "<input type='hidden' name='target_page' value='" << page << "'><button class='nav-link "
        << (current == page ? "selected" : "") << "' type='submit'><span class='nav-icon'>" << icon
        << "</span>" << label << "</button></form>";
    return out.str();
}
}

std::string buildTextReport(const HomeState& state) {
    std::ostringstream out;
    out << "SMART HOME LOAD-SHEDDING SIMULATION REPORT\n"
        << "==========================================\n\n"
        << "Power capacity: " << state.capacityWatts << " W\n"
        << "Current demand: " << SmartHome::currentDemand(state) << " W\n"
        << "Peak demand: " << state.peakWatts << " W\n"
        << "Active appliances: " << SmartHome::activeCount(state) << " / " << state.appliances.size() << "\n"
        << "Operating mode: " << (state.automaticMode ? "Automatic" : "Manual") << "\n"
        << std::fixed << std::setprecision(2)
        << "Simulated runtime: " << state.elapsedHours << " hours\n"
        << "Estimated energy consumed: " << state.energyWh/1000.0 << " kWh\n"
        << "Automatic/manual shedding events: " << state.totalShed << " appliance switches\n\n"
        << "APPLIANCE BREAKDOWN\n-------------------\n";
    for (const auto& a : state.appliances)
        out << a.name << " | " << a.watts << " W | " << priorityName(a.priority)
            << " | " << (a.on ? "ON" : "OFF") << "\n";
    out << "\nEVENT LOG\n---------\n";
    for (const auto& event : state.events) out << "- " << event << "\n";
    out << "\nNote: This is a software simulation. Values are estimated from the selected appliance wattages.\n";
    return out.str();
}

std::string buildCsvReport(const HomeState& state) {
    std::ostringstream out;
    out << "Appliance,Power_W,Priority,State\n";
    for (const auto& a : state.appliances) {
        std::string name = a.name;
        std::string safe;
        for (char c : name) { if (c == '"') safe += "\"\""; else safe += c; }
        out << '"' << safe << "\"," << a.watts << ",\"" << priorityName(a.priority) << "\",\""
            << (a.on ? "ON" : "OFF") << "\"\n";
    }
    out << "\nMetric,Value,Unit\n"
        << "Power capacity," << state.capacityWatts << ",W\n"
        << "Current demand," << SmartHome::currentDemand(state) << ",W\n"
        << "Peak demand," << state.peakWatts << ",W\n"
        << "Simulated runtime," << std::fixed << std::setprecision(2) << state.elapsedHours << ",hours\n"
        << "Energy consumed," << state.energyWh/1000.0 << ",kWh\n";
    return out.str();
}

std::string renderDashboard(const HomeState& state, const std::string& requestedPage, const std::string& notice) {
    const std::string page = (requestedPage == "appliances" || requestedPage == "control" || requestedPage == "analytics" || requestedPage == "reports") ? requestedPage : "overview";
    const int demand = SmartHome::currentDemand(state);
    const bool overloaded = demand > state.capacityWatts;
    const double percent = state.capacityWatts > 0 ? (100.0 * demand / state.capacityWatts) : 0.0;
    const int fill = static_cast<int>(std::clamp(percent, 0.0, 100.0));
    const double energyKwh = state.energyWh / 1000.0;
    std::ostringstream out;

    out << R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#0b1220"><title>Gridwise | Smart Home Energy</title><style>
:root{color-scheme:dark;--bg:#0b1220;--panel:#111c2e;--panel2:#152238;--line:#22324a;--muted:#8ea0b9;--text:#edf4ff;--cyan:#5eead4;--blue:#60a5fa;--green:#34d399;--amber:#fbbf24;--red:#fb7185}*{box-sizing:border-box}body{margin:0;background:radial-gradient(circle at 74% -12%,#17345a 0,transparent 32%),var(--bg);color:var(--text);font:14px/1.5 Inter,ui-sans-serif,system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif}.shell{max-width:1440px;margin:auto;min-height:100vh;display:grid;grid-template-columns:244px 1fr}.sidebar{border-right:1px solid var(--line);padding:26px 16px;background:rgba(10,18,31,.78);display:flex;flex-direction:column}.brand{display:flex;align-items:center;gap:11px;padding:0 10px 30px}.brand-mark{width:38px;height:38px;border-radius:12px;background:linear-gradient(145deg,#5eead4,#60a5fa);color:#071321;display:grid;place-items:center;font-size:20px;font-weight:900}.brand strong{font-size:17px;letter-spacing:.11em}.brand small{display:block;color:var(--muted);font-size:9px;letter-spacing:.16em}.nav-label{font-size:10px;color:#657993;letter-spacing:.17em;font-weight:800;padding:12px 11px}.sidebar form{margin:3px 0}.nav-link{width:100%;border:0;background:transparent;color:#a9bad0;padding:12px;border-radius:10px;text-align:left;display:flex;gap:12px;align-items:center;font:600 13px/1.2 system-ui,sans-serif;cursor:pointer}.nav-link:hover,.nav-link.selected{background:#1b2b43;color:#f2f8ff}.nav-link.selected{box-shadow:inset 3px 0 var(--cyan)}.nav-icon{width:20px;color:#7f99b8;font-size:17px;text-align:center}.sidebar-bottom{margin-top:auto;padding:16px 11px 0;border-top:1px solid var(--line);color:var(--muted);font-size:11px}.sim-bubble{display:flex;align-items:center;gap:8px;color:#a9bbd0}.live-dot,.event-dot{width:7px;height:7px;border-radius:50%;background:var(--green);box-shadow:0 0 12px #34d39988}.main{padding:27px 34px 50px;min-width:0}.topbar{display:flex;justify-content:space-between;align-items:center;gap:16px;margin-bottom:30px}.eyebrow{font-size:10px;color:var(--muted);letter-spacing:.18em;font-weight:800}.topbar h1{font-size:25px;line-height:1.2;margin:5px 0 0;letter-spacing:-.04em}.top-right{display:flex;align-items:center;gap:12px}.mode-pill,.system-pill{display:inline-flex;align-items:center;gap:8px;padding:8px 11px;border:1px solid var(--line);background:#111c2e;border-radius:99px;color:#c7d5e7;font-size:11px;font-weight:800;letter-spacing:.08em}.system-pill{color:var(--green)}.page-intro{color:var(--muted);margin:-18px 0 22px;font-size:13px}.notice{margin:0 0 18px;padding:12px 15px;background:#142b32;border:1px solid #24564f;color:#b5f5e7;border-radius:11px}.alert{margin:0 0 18px;padding:13px 16px;background:#321d29;border:1px solid #723748;color:#ffd5dc;border-radius:11px;display:flex;gap:10px;align-items:center}.alert strong{color:#fff}.kpis{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:14px;margin-bottom:18px}.card,.kpi{background:linear-gradient(155deg,#142238,#101a2b);border:1px solid var(--line);border-radius:15px}.kpi{padding:17px 18px;min-height:116px}.kpi-head{display:flex;justify-content:space-between;color:var(--muted);font-size:11px;font-weight:650}.kpi-symbol{color:#7f9ab8;font-size:17px}.kpi-value{font-size:27px;font-weight:750;letter-spacing:-.05em;margin-top:10px}.kpi-value small{font-size:12px;color:var(--muted);font-weight:600;letter-spacing:0}.kpi-foot{color:#8094ad;font-size:10px;margin-top:3px}.grid-main{display:grid;grid-template-columns:minmax(0,1.55fr) minmax(280px,.85fr);gap:16px}.card{padding:19px;margin-bottom:16px}.card-head{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:16px}.card-title{font-size:14px;font-weight:750}.card-sub{font-size:11px;color:var(--muted);margin-top:3px}.muted{color:var(--muted)}.demand-big{font-size:36px;font-weight:800;letter-spacing:-.06em}.demand-big span{font-size:14px;color:var(--muted);letter-spacing:0}.meter-labels{display:flex;justify-content:space-between;color:var(--muted);font-size:11px;margin:15px 0 8px}.meter{height:11px;background:#24344b;border-radius:20px;overflow:hidden}.meter-fill{height:100%;border-radius:20px;background:linear-gradient(90deg,#34d399,#5eead4);}.meter-fill.over{background:linear-gradient(90deg,#fbbf24,#fb7185)}.meter-note{display:flex;justify-content:space-between;gap:12px;margin-top:10px;font-size:11px}.ok{color:var(--green)}.bad{color:var(--red)}.chart{width:100%;height:auto;overflow:visible}.gridline{stroke:#273950;stroke-width:1;stroke-dasharray:3 5}.axis-label{fill:#8195af;font-size:10px}.chart-line{stroke:#5eead4;stroke-width:3;stroke-linecap:round;stroke-linejoin:round}.chart-dot{fill:#0e1b2d;stroke:#5eead4;stroke-width:2}.appliance-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:13px}.appliance-card{background:#142238;border:1px solid var(--line);border-radius:13px;padding:15px;min-width:0}.appliance-top{display:flex;justify-content:space-between;align-items:center;gap:8px}.appliance-icon{width:34px;height:34px;border-radius:10px;background:#213651;color:#9bece0;display:grid;place-items:center;font-size:19px}.status{font-size:9px;letter-spacing:.08em;font-weight:850;display:flex;align-items:center;gap:5px}.status i{width:6px;height:6px;border-radius:50%;background:var(--red)}.status.on{color:var(--green)}.status.on i{background:var(--green);box-shadow:0 0 8px #34d39999}.status.off{color:#91a1b7}.appliance-name{font-size:13px;font-weight:700;margin-top:13px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.appliance-power{font-size:21px;font-weight:800;letter-spacing:-.04em;margin-top:2px}.appliance-power span{font-size:11px;color:var(--muted);font-weight:600}.appliance-bottom{display:flex;justify-content:space-between;align-items:center;margin-top:12px}.priority-tag{font-size:9px;border-radius:99px;padding:5px 7px;font-weight:800}.priority-tag.essential{color:#7dd3fc;background:#12304a}.priority-tag.medium{color:#fcd34d;background:#3a3019}.priority-tag.low{color:#fda4af;background:#3b202c}.switch{width:36px;height:20px;border:0;border-radius:99px;padding:3px;background:#43536a;cursor:pointer}.switch span{display:block;width:14px;height:14px;border-radius:50%;background:#e8eff8;transition:transform .15s}.switch.active{background:#159b80}.switch.active span{transform:translateX(16px)}.remove-link{border:0;background:transparent;color:#8396b0;font-size:10px;padding:7px 0 0;cursor:pointer}.remove-link:hover{color:var(--red)}.inline-form{display:inline}.event-row{display:flex;align-items:flex-start;gap:10px;padding:10px 0;border-bottom:1px solid #203047}.event-row:last-child{border-bottom:0}.event-dot{flex:none;margin-top:6px;background:#60a5fa;box-shadow:none}.event-row p{margin:0;color:#b8c7da;font-size:11px}.action-button,.secondary-button,.danger-button{border:1px solid #2d4963;background:#183652;color:#dff9f4;padding:10px 14px;border-radius:9px;font-weight:750;font-size:11px;cursor:pointer}.action-button{background:linear-gradient(120deg,#0e927f,#167e9c);border:0;color:#effffb}.secondary-button{background:#18283e;color:#c5d5e8}.danger-button{background:#3a202d;border-color:#693646;color:#ffc5d0}.action-button:hover,.secondary-button:hover,.danger-button:hover{filter:brightness(1.15)}.control-row{display:flex;align-items:center;justify-content:space-between;gap:16px;padding:14px 0;border-bottom:1px solid #24344b}.control-row:last-child{border:0}.control-row strong{display:block;font-size:12px}.control-row small{color:var(--muted);font-size:10px}.field{display:flex;flex-direction:column;gap:6px;color:#aebed2;font-size:10px;font-weight:750}.field input,.field select{width:100%;background:#0c1727;border:1px solid #30435c;border-radius:8px;color:#edf4ff;padding:10px 11px;outline:none;font:inherit;font-size:12px}.field input:focus,.field select:focus{border-color:#5eead4}.form-grid{display:grid;grid-template-columns:1.4fr 1fr 1fr auto;align-items:end;gap:10px}.form-stack{display:flex;flex-direction:column;gap:12px}.inline-actions{display:flex;gap:8px;flex-wrap:wrap}.section-gap{margin-top:16px}.stat-list{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}.stat-box{background:#0d1929;border:1px solid #24364d;border-radius:11px;padding:13px}.stat-box span{display:block;color:var(--muted);font-size:10px}.stat-box strong{display:block;font-size:19px;margin-top:5px}.report-preview{white-space:pre-wrap;background:#0b1625;border:1px solid #253750;border-radius:11px;padding:16px;color:#b9cce2;font:11px/1.7 ui-monospace,SFMono-Regular,Menlo,monospace;overflow:auto}.empty{padding:28px;text-align:center;color:var(--muted);border:1px dashed #344963;border-radius:12px}.footer-note{font-size:10px;color:#71859f;margin-top:16px}.priority-list{display:grid;grid-template-columns:repeat(3,1fr);gap:9px}.priority-explain{padding:12px;border:1px solid var(--line);border-radius:10px;background:#0e1a2a}.priority-explain strong{display:block;font-size:11px}.priority-explain small{color:var(--muted);font-size:10px}.checkbox-row{display:flex;align-items:center;gap:8px;color:#b6c8dd;font-size:11px}.checkbox-row input{accent-color:#34d399}.topline{height:1px;background:var(--line);margin:20px 0}.mobile-brand{display:none}
@media(max-width:1050px){.kpis{grid-template-columns:repeat(2,1fr)}.appliance-grid{grid-template-columns:repeat(2,minmax(0,1fr))}.main{padding:24px}.grid-main{grid-template-columns:1fr}}@media(max-width:700px){.shell{display:block}.sidebar{padding:12px 14px;border-right:0;border-bottom:1px solid var(--line)}.brand{padding:0 5px 12px}.nav-label,.sidebar-bottom{display:none}.sidebar nav{display:flex;overflow-x:auto;gap:5px}.sidebar nav form{flex:none}.nav-link{white-space:nowrap;padding:9px 11px;font-size:11px}.main{padding:20px 14px}.topbar{align-items:flex-start}.topbar h1{font-size:21px}.top-right{flex-direction:column;align-items:flex-end}.system-pill{display:none}.kpis{gap:9px}.kpi{padding:13px;min-height:102px}.kpi-value{font-size:23px}.appliance-grid{grid-template-columns:repeat(2,minmax(0,1fr));gap:9px}.appliance-card{padding:12px}.form-grid{grid-template-columns:1fr 1fr}.form-grid .wide{grid-column:1/-1}.stat-list{grid-template-columns:1fr 1fr}.card{padding:15px}}
</style></head><body><div class="shell">)HTML";

    out << "<aside class='sidebar'><div class='brand'><div class='brand-mark'>G</div><div><strong>GRIDWISE</strong><small>HOME ENERGY SYSTEM</small></div></div><div class='nav-label'>WORKSPACE</div><nav>"
        << navItem(state, "overview", page, "⌂", "Overview")
        << navItem(state, "appliances", page, "▦", "Appliances")
        << navItem(state, "control", page, "ϟ", "Load control")
        << navItem(state, "analytics", page, "▥", "Analytics")
        << navItem(state, "reports", page, "▤", "Reports")
        << "</nav><div class='sidebar-bottom'><div class='sim-bubble'><i class='live-dot'></i> Local simulation mode</div><p>Software-only model<br>All readings are simulated.</p></div></aside>";

    out << "<main class='main'><header class='topbar'><div><div class='eyebrow'>SMART HOME / ENERGY MANAGEMENT</div><h1>" << pageTitle(page) << "</h1></div><div class='top-right'><span class='mode-pill'>" << (state.automaticMode ? "✦ AUTO MODE" : "◉ MANUAL MODE") << "</span><span class='system-pill'><i class='live-dot'></i> SIMULATOR READY</span></div></header>";
    if (!notice.empty()) out << "<div class='notice'>✓ " << escapeHtml(notice) << "</div>";
    if (overloaded) out << "<div class='alert'><span>⚠</span><div><strong>Peak demand detected.</strong> Current demand is " << demand << " W, exceeding the " << state.capacityWatts << " W capacity by " << (demand-state.capacityWatts) << " W.</div></div>";

    out << "<section class='kpis'>"
        << "<div class='kpi'><div class='kpi-head'>CURRENT DEMAND <span class='kpi-symbol'>ϟ</span></div><div class='kpi-value'>" << demand << " <small>W</small></div><div class='kpi-foot " << (overloaded ? "bad" : "ok") << "'>" << (overloaded ? "Above safe capacity" : "Within configured capacity") << "</div></div>"
        << "<div class='kpi'><div class='kpi-head'>POWER CAPACITY <span class='kpi-symbol'>▤</span></div><div class='kpi-value'>" << state.capacityWatts << " <small>W</small></div><div class='kpi-foot'>Configured household limit</div></div>"
        << "<div class='kpi'><div class='kpi-head'>ACTIVE APPLIANCES <span class='kpi-symbol'>⌁</span></div><div class='kpi-value'>" << SmartHome::activeCount(state) << " <small>/ " << state.appliances.size() << "</small></div><div class='kpi-foot'>" << SmartHome::essentialCount(state) << " essential loads active</div></div>"
        << "<div class='kpi'><div class='kpi-head'>ENERGY CONSUMED <span class='kpi-symbol'>◷</span></div><div class='kpi-value'>" << std::fixed << std::setprecision(2) << energyKwh << " <small>kWh</small></div><div class='kpi-foot'>Over " << state.elapsedHours << " simulated hours</div></div>"
        << "</section>";

    if (page == "overview") {
        out << "<div class='grid-main'><div><section class='card'><div class='card-head'><div><div class='card-title'>Live household load</div><div class='card-sub'>Estimated power draw across all active appliances</div></div><span class='mode-pill'>" << (overloaded ? "OVER LIMIT" : "NORMAL") << "</span></div><div class='demand-big'>" << demand << " <span>W / " << state.capacityWatts << " W</span></div><div class='meter-labels'><span>0 W</span><span>Capacity utilization: <b class='" << (overloaded ? "bad" : "ok") << "'>" << std::fixed << std::setprecision(0) << percent << "%</b></span></div><div class='meter'><div class='meter-fill " << (overloaded ? "over" : "") << "' style='width:" << fill << "%'></div></div><div class='meter-note'><span class='muted'>" << (overloaded ? "Reduce demand to restore headroom." : "Available headroom") << "</span><b class='" << (overloaded ? "bad" : "ok") << "'>" << (overloaded ? demand-state.capacityWatts : state.capacityWatts-demand) << " W " << (overloaded ? "over" : "free") << "</b></div><div class='topline'></div><div class='inline-actions'>";
        formStart(out, state, "overview", "run_shedding"); out << "<button class='action-button' type='submit'>⚡ Run load shedding</button></form>";
        formStart(out, state, "overview", "simulate"); out << "<input type='hidden' name='hours' value='1'><button class='secondary-button' type='submit'>Simulate 1 hour</button></form>";
        out << "</div></section><section class='card'><div class='card-head'><div><div class='card-title'>Demand history</div><div class='card-sub'>Recent simulated power-demand readings</div></div><span class='muted' style='font-size:10px'>WATTS</span></div>" << chartSvg(state) << "</section></div>"
            << "<div><section class='card'><div class='card-head'><div><div class='card-title'>Appliance snapshot</div><div class='card-sub'>Current device status</div></div>";
        formStart(out, state, "appliances", "navigate"); out << "<input type='hidden' name='target_page' value='appliances'><button class='secondary-button' type='submit'>Manage</button></form></div>" << applianceCards(state) << "</section><section class='card'><div class='card-head'><div><div class='card-title'>Recent activity</div><div class='card-sub'>Latest simulation events</div></div></div>" << eventsHtml(state) << "</section></div></div>";
    } else if (page == "appliances") {
        out << "<section class='card'><div class='card-head'><div><div class='card-title'>Household appliances</div><div class='card-sub'>Switch devices on or off and review their assigned priority.</div></div><span class='muted' style='font-size:11px'>" << state.appliances.size() << " DEVICES</span></div>";
        if (state.appliances.empty()) out << "<div class='empty'>No appliances yet. Add your first device below.</div>";
        else out << "<div class='appliance-grid'>" << applianceCards(state) << "</div>";
        out << "</section><section class='card'><div class='card-head'><div><div class='card-title'>Add an appliance</div><div class='card-sub'>Enter the rated power shown on the appliance label.</div></div></div><form method='post' action='/'><input type='hidden' name='action' value='add'>";
        hiddenState(out, state, "appliances");
        out << "<div class='form-grid'><label class='field wide'>Appliance name<input name='new_name' maxlength='32' placeholder='e.g. Washing machine' required></label><label class='field'>Power (W)<input name='new_watts' type='number' min='1' max='20000' value='400' required></label><label class='field'>Priority<select name='new_priority'><option value='1'>Essential</option><option value='2' selected>Medium</option><option value='3'>Low</option></select></label><label class='field checkbox-row'><span>Start switched ON</span><input type='checkbox' name='new_on' value='1'></label><div><button class='action-button' type='submit'>＋ Add appliance</button></div></div></form></section>";
    } else if (page == "control") {
        out << "<div class='grid-main'><div><section class='card'><div class='card-head'><div><div class='card-title'>Load management</div><div class='card-sub'>Choose how the simulator responds when demand exceeds capacity.</div></div></div><div class='control-row'><div><strong>Automatic load shedding</strong><small>Switches off lower-priority loads until demand is within capacity.</small></div><div class='inline-actions'>";
        formStart(out, state, "control", "set_mode"); out << "<input type='hidden' name='new_mode' value='AUTO'><button class='" << (state.automaticMode ? "action-button" : "secondary-button") << "' type='submit'>Enable auto</button></form>";
        formStart(out, state, "control", "set_mode"); out << "<input type='hidden' name='new_mode' value='MANUAL'><button class='" << (!state.automaticMode ? "action-button" : "secondary-button") << "' type='submit'>Manual</button></form></div></div>";
        out << "<div class='control-row'><div><strong>Power capacity</strong><small>Maximum supported household demand.</small></div><form method='post' action='/' class='inline-form'><input type='hidden' name='action' value='set_capacity'>";
        hiddenState(out, state, "control");
        out << "<div class='inline-actions'><input class='field-input' style='width:110px;background:#0c1727;border:1px solid #30435c;border-radius:8px;color:#edf4ff;padding:9px' name='new_capacity' type='number' min='500' max='50000' value='" << state.capacityWatts << "'><button class='secondary-button' type='submit'>Update</button></div></form></div>";
        out << "<div class='control-row'><div><strong>Run load-shedding algorithm</strong><small>Preserves essential appliances and sheds lower-priority loads first.</small></div>";
        formStart(out, state, "control", "run_shedding"); out << "<button class='action-button' type='submit'>Run algorithm</button></form></div>";
        out << "<div class='control-row'><div><strong>Simulate usage duration</strong><small>Energy = current demand × simulated hours.</small></div><form method='post' action='/'><input type='hidden' name='action' value='simulate'>";
        hiddenState(out, state, "control");
        out << "<div class='inline-actions'><input style='width:90px;background:#0c1727;border:1px solid #30435c;border-radius:8px;color:#edf4ff;padding:9px' type='number' name='hours' min='0.25' max='24' step='0.25' value='1'><button class='secondary-button' type='submit'>Simulate</button></div></form></div></section></div>";
        out << "<div><section class='card'><div class='card-title'>Shedding priority</div><div class='card-sub'>Automatic mode follows this order.</div><div class='priority-list section-gap'><div class='priority-explain'><strong style='color:#fda4af'>1 · Low</strong><small>Shed first</small></div><div class='priority-explain'><strong style='color:#fcd34d'>2 · Medium</strong><small>Shed next</small></div><div class='priority-explain'><strong style='color:#7dd3fc'>3 · Essential</strong><small>Protected</small></div></div><p class='footer-note'>Within each priority, the highest-wattage appliance is considered first. Essential loads are not automatically switched off.</p></section><section class='card'><div class='card-title'>Latest events</div><div class='section-gap'>" << eventsHtml(state) << "</div></section></div></div>";
    } else if (page == "analytics") {
        out << "<section class='card'><div class='card-head'><div><div class='card-title'>Power demand trend</div><div class='card-sub'>Latest readings recorded during this simulation session.</div></div><span class='mode-pill'>PEAK: " << state.peakWatts << " W</span></div>" << chartSvg(state) << "</section><section class='card'><div class='card-head'><div><div class='card-title'>Energy and demand metrics</div><div class='card-sub'>Calculated by the C++ simulation engine.</div></div></div><div class='stat-list'><div class='stat-box'><span>Peak demand</span><strong>" << state.peakWatts << " W</strong></div><div class='stat-box'><span>Energy consumed</span><strong>" << std::fixed << std::setprecision(2) << energyKwh << " kWh</strong></div><div class='stat-box'><span>Runtime</span><strong>" << state.elapsedHours << " h</strong></div><div class='stat-box'><span>Capacity utilization</span><strong>" << std::setprecision(0) << percent << "%</strong></div><div class='stat-box'><span>Appliance switches by shedding</span><strong>" << state.totalShed << "</strong></div><div class='stat-box'><span>Active essential loads</span><strong>" << SmartHome::essentialCount(state) << "</strong></div></div></section>";
    } else if (page == "reports") {
        out << "<section class='card'><div class='card-head'><div><div class='card-title'>Simulation summary</div><div class='card-sub'>Export a snapshot of the current household state.</div></div></div><div class='stat-list'><div class='stat-box'><span>Current demand</span><strong>" << demand << " W</strong></div><div class='stat-box'><span>Peak demand</span><strong>" << state.peakWatts << " W</strong></div><div class='stat-box'><span>Energy consumed</span><strong>" << std::fixed << std::setprecision(2) << energyKwh << " kWh</strong></div></div><div class='topline'></div><div class='inline-actions'>";
        formStart(out, state, "reports", "download_txt"); out << "<button class='action-button' type='submit'>↓ Download text report</button></form>";
        formStart(out, state, "reports", "download_csv"); out << "<button class='secondary-button' type='submit'>↓ Download CSV</button></form>";
        out << "</div></section><section class='card'><div class='card-title'>Report preview</div><div class='card-sub'>Current appliance breakdown.</div><div class='report-preview section-gap'>";
        for (const auto& a : state.appliances) out << escapeHtml(a.name) << "  ·  " << a.watts << " W  ·  " << priorityName(a.priority) << "  ·  " << (a.on ? "ON" : "OFF") << "\n";
        out << "\nCapacity: " << state.capacityWatts << " W\nCurrent demand: " << demand << " W\nEnergy consumed: " << std::fixed << std::setprecision(2) << energyKwh << " kWh\n" << "</div></section>";
    }

    formStart(out, state, page, "reset");
    out << "<div class='footer-note' style='display:flex;justify-content:space-between;gap:12px;align-items:center'><span>GRIDWISE · C++17 SIMULATION ENGINE · No physical devices are connected.</span><button type='submit' class='remove-link'>Reset demo scenario</button></div></form>";
    out << "</main></div></body></html>";
    return out.str();
}
