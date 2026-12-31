"""The Lord of Ash: fire, molten iron, a burnt crown."""
import numpy as np
from kit import *
def atlas(): return None
def sounds():
    return {"fall": space(add(drive(osc(curve(1.5,(0,90),(1.5,30)))*decay(1.5,.4),4), (band(noise(1.5),100,2000)*decay(1.5,.3),.6)),.8),
            "tell": sweep(noise(.6),[(0,300),(.6,2000)])*curve(.6,(0,0),(.5,1),(.6,0))}
