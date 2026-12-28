"""WAM-4 and its solar station: the mission logic, as a small simulation.

CONCEPT ONLY. This decides when the pair may fly and when it must stay home.
It has never controlled a real aircraft.
"""
from dataclasses import dataclass, field

STEPS = ["DOCKED", "OPENING", "LIFT", "CRUISE", "RETURN", "LANDING", "CLOSING"]


@dataclass
class Site:
    wind_ms: float = 3.0
    air_c: float = 36.0
    dust: bool = False
    permission: bool = True      # today's flight approval, given by a person
    person_says_go: bool = True  # a named human releases every flight
    station_wh: float = 5120.0


@dataclass
class Pair:
    aircraft_wh: float = 324.0
    state: str = "DOCKED"
    log: list = field(default_factory=list)


def reasons_to_stay(site: Site, pair: Pair) -> list:
    """Every reason not to fly. An empty list means go."""
    no = []
    if not site.permission: no.append("no flight approval today")
    if not site.person_says_go: no.append("nobody has released the flight")
    if site.wind_ms > 8.0: no.append(f"wind {site.wind_ms:.0f} m/s, limit 8")
    if site.air_c > 50.0: no.append(f"air {site.air_c:.0f} C, limit 50")
    if site.dust: no.append("dust storm")
    if pair.aircraft_wh < 0.90 * 324.0: no.append("aircraft not charged")
    if site.station_wh < 1000.0: no.append("station battery low")
    return no


def must_return(pair: Pair, site: Site, km_home: float, link_lost_s: float = 0.0) -> bool:
    """Home early beats home late."""
    wh_home = km_home / 42.7 * 111.0            # cruise at 42.7 km/h on 111 W
    reserve = 0.20 * 324.0 + 21.0               # never touched, plus one landing
    return (pair.aircraft_wh - wh_home <= reserve
            or site.wind_ms > 8.0 or site.dust or link_lost_s > 10.0)


def fly(site: Site, pair: Pair, plan_km: float = 60.0, weather=None) -> list:
    """Run one flight, a minute at a time. weather(minute, site) may change the day."""
    no = reasons_to_stay(site, pair)
    if no:
        pair.log.append("STAY: " + ", ".join(no))
        return pair.log
    for s in ("OPENING", "LIFT"):
        pair.state = s; pair.log.append(s)
    pair.aircraft_wh -= 21.0                     # one take-off
    pair.state = "CRUISE"; pair.log.append("CRUISE")
    km, minute = 0.0, 0
    while km < plan_km:
        minute += 1; km += 42.7 / 60; pair.aircraft_wh -= 111.0 / 60
        if weather: weather(minute, site)
        km_home = min(km, plan_km - km)          # the route is a loop
        if must_return(pair, site, km_home):
            pair.log.append(f"EARLY RETURN at minute {minute}")
            pair.aircraft_wh -= km_home / 42.7 * 111.0
            break
    pair.state = "RETURN"; pair.log.append("RETURN")
    pair.aircraft_wh -= 21.0                     # one landing
    for s in ("LANDING", "CLOSING", "DOCKED"):
        pair.state = s; pair.log.append(s)
    need = 324.0 - pair.aircraft_wh
    site.station_wh -= need / 0.90; pair.aircraft_wh = 324.0
    pair.log.append(f"CHARGED {need:.0f} Wh")
    return pair.log


if __name__ == "__main__":
    print("A good morning:"); print("  ", fly(Site(), Pair()))
    print("Dust arrives at minute 20:")
    print("  ", fly(Site(), Pair(), weather=lambda m, s: setattr(s, "dust", m >= 20)))
    print("No approval:"); print("  ", fly(Site(permission=False), Pair()))
