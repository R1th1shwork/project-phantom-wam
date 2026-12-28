import sys, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).parents[1]))
from mission import *

def test_good_day_completes(): 
    p = Pair(); log = fly(Site(), p); assert log[-2] == "DOCKED" and not any("EARLY" in l for l in log)
def test_no_approval_no_flight(): assert fly(Site(permission=False), Pair())[0].startswith("STAY")
def test_a_person_must_release(): assert fly(Site(person_says_go=False), Pair())[0].startswith("STAY")
def test_wind_keeps_it_home(): assert "wind" in fly(Site(wind_ms=9), Pair())[0]
def test_dust_brings_it_home():
    log = fly(Site(), Pair(), weather=lambda m, s: setattr(s, "dust", m >= 20)); assert "EARLY RETURN at minute 20" in log
def test_reserve_is_never_used():
    p = Pair(); low = []
    orig = p.aircraft_wh
    fly(Site(), p, plan_km=400, weather=lambda m, s: low.append(p.aircraft_wh)); assert min(low) > 0.2 * 324
def test_lost_link_returns(): assert must_return(Pair(), Site(), 1.0, link_lost_s=11)
