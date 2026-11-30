#!/usr/bin/env python3
"""Build soil_sensor.zap from Nordic's stock data models. Run inside the NCS
toolchain container (see README note in prj.conf); then `west zap-generate`.
Endpoints: 0 root + Power Source, 1 temperature, 2 humidity, 3/4 soil (SENSE1/2)."""
import copy, json, os, sys
ncs, out = sys.argv[1], sys.argv[2]
load = lambda p: json.load(open(os.path.join(ncs, p)))
base = load("nrf/samples/matter/temperature_sensor/src/default_zap/temperature_sensor.zap")
weather = load("nrf/applications/matter_weather_station/src/default_zap/weather-station.zap")
allc = load("modules/lib/matter/examples/all-clusters-app/all-clusters-common/all-clusters-app.zap")

def cluster(zap, name, etype=None):
    for e in zap["endpointTypes"]:
        if etype and e["name"] != etype:
            continue
        for c in e["clusters"]:
            if c["name"] == name and c["side"] == "server" and c.get("enabled"):
                return copy.deepcopy(c)
    raise KeyError(name)

root, temp = base["endpointTypes"]
temp["name"] = "MA-tempsensor"

# CR2032: battery + replaceable (feature map 0x0A).
ps = cluster(weather, "Power Source")
by_name = {a["name"]: a for a in ps["attributes"]}
for name, code, typ, like in (("BatReplacementDescription", 19, "char_string", "Description"),
                              ("BatQuantity", 25, "int8u", "Order")):
    if name not in by_name:
        a = copy.deepcopy(by_name[like])
        a["name"], a["code"], a["type"] = name, code, typ
        ps["attributes"].append(a)
defaults = {"Status": "1", "Order": "0", "Description": "CR2032", "BatPresent": "1", "BatReplaceability": "2",
            "BatReplacementNeeded": "0", "BatQuantity": "1", "BatReplacementDescription": "CR2032",
            "BatChargeLevel": "0", "FeatureMap": "10"}
drop = {"BatTimeRemaining", "BatChargeState", "BatFunctionalWhileCharging"}
for a in ps["attributes"]:
    if a["name"] in drop:
        a["included"] = 0
    elif a["name"] in defaults:
        a["included"], a["storageOption"], a["defaultValue"] = 1, "RAM", defaults[a["name"]]
root["clusters"].append(ps)

# No user-active-mode trigger: the board has no button and long idle time is off.
for c in root["clusters"]:
    if c["name"] == "ICD Management" and c["side"] == "server":
        for a in c["attributes"]:
            if a["name"].startswith("UserActiveModeTrigger"):
                a["included"] = 0

def endpoint_type(name, code, version, clusters):
    dt = {"code": code, "profileId": 259, "label": name, "name": name, "deviceTypeOrder": 0}
    return {"name": name, "deviceTypeRef": dt, "deviceTypes": [dict(dt)], "deviceVersions": [version],
            "deviceIdentifiers": [code], "deviceTypeName": name, "deviceTypeCode": code,
            "deviceTypeProfileId": 259, "clusters": clusters}

common = lambda: [cluster(base, "Identify"), cluster(base, "Descriptor")]
hum = endpoint_type("MA-humiditysensor", 775, 2, common() + [cluster(weather, "Relative Humidity Measurement")])
soil = lambda: endpoint_type("MA-soilsensor", 69, 1, common() + [cluster(allc, "Soil Measurement")])
types = [root, temp, hum, soil()]
for i, t in enumerate(types):
    t["id"] = i + 1
base["endpointTypes"] = types
# Both soil endpoints share one endpoint type.
base["endpoints"] = [{"endpointTypeName": types[min(i, 3)]["name"], "endpointTypeIndex": min(i, 3), "profileId": 259,
                      "endpointId": i, "networkId": 0, "parentEndpointIdentifier": None} for i in range(5)]
rel = os.path.relpath(os.path.join(ncs, "modules/lib/matter/src/app/zap-templates"), os.path.dirname(out))
for p in base["package"]:
    p["path"] = os.path.join(rel, "zcl/zcl.json" if p["path"].endswith("zcl.json") else "app-templates.json")
json.dump(base, open(out, "w"), indent=2)
print("wrote", out, [(e["endpointId"], e["endpointTypeName"]) for e in base["endpoints"]])
