// Optional div-ide DAP extensions. Stream telemetry while the VM runs and
// deliver a consistent view of the selected process with each stopped event.
struct Studio {
    bool enabled = false;
    size_t bytes = 0;
    Json batch   = Json::array();
    Json view    = Json::object();

    void collect(const string &line) {
        std::vector<string> row;
        for (size_t pos = 5;;) {
            auto end = line.find('\t', pos);
            row.push_back(line.substr(pos, end - pos));
            if (end == string::npos)
                break;
            pos = end + 1;
        }
        const auto &tag = row.front();
        if (tag == "B" && row.size() == 3) {
            view["source"] = {{"path", row[1]}};
            view["line"]   = std::stoi(row[2]);
        } else if (tag == "C" && row.size() == 4) {
            view["rootId"]     = std::stoi(row[2]);
            view["selectedId"] = std::stoi(row[3]);
        } else if (tag == "P" && row.size() == 4)
            view["threads"].push_back(
                {{"name", row[1]}, {"id", std::stoi(row[2])}, {"status", std::stoi(row[3])}});
        else if (tag == "F" && row.size() == 5)
            view["stackFrames"].push_back({{"name", row[1]},
                                           {"id", std::stoi(row[2])},
                                           {"source", {{"path", row[3]}}},
                                           {"line", std::stoi(row[4])}});
        else if (tag == "V" && row.size() >= 4) {
            for (size_t i = 4; i < row.size(); ++i)
                row[3] += "\t" + row[i];
            view["variables"].push_back({{"scope", row[1]}, {"name", row[2]}, {"value", row[3]}});
        } else if (tag == "POINT" || tag == "W" || tag == "L")
            view["metadata"].push_back(row);
        else if (tag != "E" && tag != "H" && tag != "M" && tag != "FAULT") {
            bytes += line.size();
            batch.push_back(row);
        }
    }

    string command(const string &cmd, const Json &a) const {
        static const std::map<string, string> modes = {{"continue", "c"},
                                                       {"stepIn", "s"},
                                                       {"stepOut", "u"},
                                                       {"next", "o"},
                                                       {"bennu/nextFrame", "n"}};
        if (modes.count(cmd)) {
            if (a.value("preserveStep", false))
                return "r";
            string data = modes.at(cmd);
            if (a.contains("contact"))
                data += "!" + std::to_string(a["contact"].at(0).get<int>()) + "," +
                        std::to_string(a["contact"].at(1).get<int>());
            if (a.value("visual", false))
                data += "~";
            if (a.value("continuous", false))
                data += "^";
            if (a.value("curves", false))
                data += "*";
            return data;
        }
        if (cmd == "stepBack")
            return "b";
        if (cmd == "bennu/saveSnapshot")
            return "k";
        if (cmd == "bennu/restoreSnapshot")
            return "j";
        if (cmd == "bennu/selectFrame" || cmd == "bennu/selectProcess")
            return string(cmd == "bennu/selectFrame" ? "f\t" : "i\t") +
                   std::to_string(a.at("id").get<int>());
        if (cmd == "bennu/toggleDataBreakpoint" || cmd == "bennu/editVariable") {
            string key = a.at("scope").get<string>() + "\t" + a.at("name").get<string>() + "\t";
            return cmd == "bennu/editVariable" ? "e\t" + key + a.at("value").get<string>()
                                               : "d\t" + key;
        }
        if (cmd == "bennu/seek")
            return "z " + std::to_string(a.at("step").get<int>()) + " " +
                   a.at("clock").get<string>() + "\t" + a.at("readings").get<string>() + "\t" +
                   a.at("points").get<string>();
        throw Error("Unsupported studio request: " + cmd);
    }
};
