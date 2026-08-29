import math
import requests
from threading import Thread

from kivy.app import App
from kivy.clock import Clock
from kivy.uix.boxlayout import BoxLayout
from kivy.uix.gridlayout import GridLayout
from kivy.uix.tabbedpanel import TabbedPanel, TabbedPanelHeader
from kivy.uix.widget import Widget
from kivy.uix.label import Label
from kivy.uix.slider import Slider
from kivy.graphics import Color, Ellipse, Line, Rectangle

ESP_URL = "http://192.168.4.1/set_arm"

# Link lengths in mm
L1 = 200.0
L2 = 150.0
L3 = 130.0

# =====================================================
# DYNAMIC 2D ROBOT ARM VISUALIZER (KIVY CANVAS)
# =====================================================
class ArmVisualizer(Widget):
    def __init__(self, **kwargs):
        super().__init__(**kwargs)
        self.target_x = 250.0
        self.target_y = 100.0
        self.target_theta = 0.0
        self.is_reachable = True
        self.on_target_change_callback = None
        
        self.bind(pos=self.draw_arm, size=self.draw_arm)

    def set_target(self, x, y, theta):
        self.target_x = x
        self.target_y = y
        self.target_theta = theta
        self.draw_arm()

    def to_canvas(self, wx, wy):
        scale = 0.6
        origin_x = self.center_x
        origin_y = self.y + 80
        cx = origin_x + (wx * scale)
        cy = origin_y + (wy * scale)
        return cx, cy

    def to_world(self, cx, cy):
        scale = 0.6
        origin_x = self.center_x
        origin_y = self.y + 80
        wx = (cx - origin_x) / scale
        wy = (cy - origin_y) / scale
        return wx, wy

    def draw_arm(self, *args):
        self.canvas.clear()
        
        scale = 0.6
        p0_cx, p0_cy = self.to_canvas(0, 0)
        max_r = (L1 + L2 + L3) * scale

        theta_rad = math.radians(self.target_theta)
        wrist_x = self.target_x - L3 * math.cos(theta_rad)
        wrist_y = self.target_y - L3 * math.sin(theta_rad)

        c = math.sqrt(wrist_x**2 + wrist_y**2)
        max_reach = L1 + L2
        min_reach = abs(L1 - L2)

        self.is_reachable = (min_reach <= c <= max_reach) and (c != 0)

        with self.canvas:
            # Reach Boundary
            Color(0.2, 0.2, 0.2, 1)
            Line(circle=(p0_cx, p0_cy, max_r), width=1, dash_offset=5)

            # Base Platform
            Color(0.3, 0.3, 0.3, 1)
            Rectangle(pos=(p0_cx - 25, p0_cy - 10), size=(50, 10))

            if self.is_reachable:
                alpha = math.atan2(wrist_y, wrist_x)
                cos_beta = (L1**2 + c**2 - L2**2) / (2.0 * L1 * c)
                cos_beta = max(-1.0, min(1.0, cos_beta))
                beta = math.acos(cos_beta)
                phi1 = alpha + beta

                j2_x = L1 * math.cos(phi1)
                j2_y = L1 * math.sin(phi1)

                p1 = (p0_cx, p0_cy)
                p2 = self.to_canvas(j2_x, j2_y)
                p3 = self.to_canvas(wrist_x, wrist_y)
                p4 = self.to_canvas(self.target_x, self.target_y)

                # Link 1 ( Shoulder -> Elbow )
                Color(0, 0.67, 0.71, 1)
                Line(points=[p1[0], p1[1], p2[0], p2[1]], width=4)

                # Link 2 ( Elbow -> Wrist )
                Color(1, 0.18, 0.38, 1)
                Line(points=[p2[0], p2[1], p3[0], p3[1]], width=3)

                # Link 3 ( Wrist -> End-Effector )
                Color(0.94, 0.54, 0.36, 1)
                Line(points=[p3[0], p3[1], p4[0], p4[1]], width=2)

                # Joint Circles
                Color(0.9, 0.9, 0.9, 1)
                for pt in [p1, p2, p3]:
                    Ellipse(pos=(pt[0] - 5, pt[1] - 5), size=(10, 10))

                # Target Handle
                Color(0, 1, 0.8, 1)
                Ellipse(pos=(p4[0] - 6, p4[1] - 6), size=(12, 12))

            else:
                # Out-of-reach line
                p4 = self.to_canvas(self.target_x, self.target_y)
                Color(1, 0, 0, 1)
                Line(points=[p0_cx, p0_cy, p4[0], p4[1]], width=1, dash_offset=2)
                Ellipse(pos=(p4[0] - 6, p4[1] - 6), size=(12, 12))

    # Canvas Touch-to-Drag Handler
    def on_touch_down(self, touch):
        if self.collide_point(*touch.pos):
            self.process_drag(touch)
            return True

    def on_touch_move(self, touch):
        if self.collide_point(*touch.pos):
            self.process_drag(touch)
            return True

    def process_drag(self, touch):
        wx, wy = self.to_world(touch.x, touch.y)
        self.target_x = max(-300.0, min(480.0, wx))
        self.target_y = max(-150.0, min(450.0, wy))
        self.draw_arm()

        if self.on_target_change_callback:
            self.on_target_change_callback(self.target_x, self.target_y)


# =====================================================
# TOUCH JOYSTICK WIDGET
# =====================================================
class Joystick(Widget):
    def __init__(self, **kwargs):
        super().__init__(**kwargs)
        self.vector_x = 0.0
        self.vector_y = 0.0
        self.bind(pos=self.update_graphics, size=self.update_graphics)

    def update_graphics(self, *args):
        self.canvas.clear()
        cx, cy = self.center
        r = min(self.width, self.height) / 2.2
        with self.canvas:
            Color(0.18, 0.18, 0.18, 1)
            Ellipse(pos=(cx - r, cy - r), size=(r * 2, r * 2))
            Color(1, 0.18, 0.38, 1)
            stick_x = cx + (self.vector_x * r * 0.6)
            stick_y = cy + (self.vector_y * r * 0.6)
            Ellipse(pos=(stick_x - 20, stick_y - 20), size=(40, 40))

    def on_touch_down(self, touch):
        if self.collide_point(*touch.pos):
            self.process_touch(touch)
            return True

    def on_touch_move(self, touch):
        if self.collide_point(*touch.pos):
            self.process_touch(touch)
            return True

    def on_touch_up(self, touch):
        self.vector_x = 0.0
        self.vector_y = 0.0
        self.update_graphics()

    def process_touch(self, touch):
        cx, cy = self.center
        r = min(self.width, self.height) / 2.2
        dx = touch.x - cx
        dy = touch.y - cy
        dist = math.sqrt(dx * dx + dy * dy)
        if dist > r:
            dx = (dx / dist) * r
            dy = (dy / dist) * r
        self.vector_x = dx / r
        self.vector_y = dy / r
        self.update_graphics()


# =====================================================
# MAIN KIVY APPLICATION
# =====================================================
class RobotApp(App):
    def build(self):
        self.state = {
            'x': 250.0,
            'y': 100.0,
            'theta': 0.0,
            'base': 90.0,
            'finger': 90.0,
            'frotate': 90.0
        }

        tp = TabbedPanel(do_default_tab=False)

        # -------------------------------------------------
        # PAGE 1: NORMAL MODE (DUAL JOYSTICKS + SLIDERS)
        # -------------------------------------------------
        tab_norm = TabbedPanelHeader(text='NORMAL')
        norm_layout = BoxLayout(orientation='vertical', padding=10, spacing=10)

        joy_layout = BoxLayout(orientation='horizontal', size_hint=(1, 0.65))

        # Joystick 2 (Left) -> Base / Wrist
        j2_box = BoxLayout(orientation='vertical')
        j2_box.add_widget(Label(text="Joystick 2 (Wrist / Base)", size_hint=(1, 0.15), color=(0, 0.67, 0.71, 1)))
        self.joy2 = Joystick()
        j2_box.add_widget(self.joy2)

        # Joystick 1 (Right) -> XY End-Effector
        j1_box = BoxLayout(orientation='vertical')
        j1_box.add_widget(Label(text="Joystick 1 (End-Effector XY)", size_hint=(1, 0.15), color=(0, 0.67, 0.71, 1)))
        self.joy1 = Joystick()
        j1_box.add_widget(self.joy1)

        joy_layout.add_widget(j2_box)
        joy_layout.add_widget(j1_box)

        # Auxiliary Sliders (Finger / FRotate)
        norm_sliders = GridLayout(cols=2, size_hint=(1, 0.35), spacing=5)

        norm_sliders.add_widget(Label(text="Finger Clamp:"))
        self.s_finger_norm = Slider(min=0, max=180, value=90)
        norm_sliders.add_widget(self.s_finger_norm)

        norm_sliders.add_widget(Label(text="Finger Rotation (rFinger):"))
        self.s_frotate_norm = Slider(min=0, max=180, value=90)
        norm_sliders.add_widget(self.s_frotate_norm)

        norm_layout.add_widget(joy_layout)
        norm_layout.add_widget(norm_sliders)
        tab_norm.content = norm_layout

        # -------------------------------------------------
        # PAGE 2: ADVANCE MODE (2D CANVAS VISUALIZER + SLIDERS)
        # -------------------------------------------------
        tab_adv = TabbedPanelHeader(text='ADVANCE')
        adv_layout = BoxLayout(orientation='vertical', padding=10, spacing=10)

        # Interactive Canvas Visualizer
        self.arm_vis = ArmVisualizer(size_hint=(1, 0.55))
        self.arm_vis.on_target_change_callback = self.on_canvas_drag

        # Reach Status Indicator
        self.lbl_status = Label(text="Status: IN REACH", size_hint=(1, 0.05), color=(0, 1, 0.5, 1))

        # Full Slider Control Panel
        adv_sliders = GridLayout(cols=2, size_hint=(1, 0.40), spacing=5)

        adv_sliders.add_widget(Label(text="Target X (mm):"))
        self.s_x = Slider(min=-300, max=480, value=250, step=0.5)
        adv_sliders.add_widget(self.s_x)

        adv_sliders.add_widget(Label(text="Target Y (mm):"))
        self.s_y = Slider(min=-150, max=450, value=100, step=0.5)
        adv_sliders.add_widget(self.s_y)

        adv_sliders.add_widget(Label(text="Pitch Theta (°):"))
        self.s_theta = Slider(min=-180, max=180, value=0, step=1)
        adv_sliders.add_widget(self.s_theta)

        adv_sliders.add_widget(Label(text="Base Angle (°):"))
        self.s_base = Slider(min=0, max=180, value=90, step=1)
        adv_sliders.add_widget(self.s_base)

        adv_sliders.add_widget(Label(text="Finger Clamp:"))
        self.s_finger_adv = Slider(min=0, max=180, value=90, step=1)
        adv_sliders.add_widget(self.s_finger_adv)

        adv_sliders.add_widget(Label(text="Finger Rotation:"))
        self.s_frotate_adv = Slider(min=0, max=180, value=90, step=1)
        adv_sliders.add_widget(self.s_frotate_adv)

        # Slider Event Bindings
        self.s_x.bind(value=self.on_slider_change)
        self.s_y.bind(value=self.on_slider_change)
        self.s_theta.bind(value=self.on_slider_change)
        self.s_base.bind(value=self.on_slider_change)
        self.s_finger_adv.bind(value=self.on_slider_change)
        self.s_frotate_adv.bind(value=self.on_slider_change)

        self.s_finger_norm.bind(value=self.on_norm_slider_change)
        self.s_frotate_norm.bind(value=self.on_norm_slider_change)

        adv_layout.add_widget(self.arm_vis)
        adv_layout.add_widget(self.lbl_status)
        adv_layout.add_widget(adv_sliders)
        tab_adv.content = adv_layout

        tp.add_widget(tab_norm)
        tp.add_widget(tab_adv)

        # 10Hz Async Control Loop
        Clock.schedule_interval(self.update_loop, 0.1)

        return tp

    def on_canvas_drag(self, x, y):
        self.state['x'] = round(x, 1)
        self.state['y'] = round(y, 1)
        self.s_x.value = self.state['x']
        self.s_y.value = self.state['y']
        self.update_visualizer()
        self.send_to_esp()

    def on_slider_change(self, instance, value):
        self.state['x'] = self.s_x.value
        self.state['y'] = self.s_y.value
        self.state['theta'] = self.s_theta.value
        self.state['base'] = self.s_base.value
        self.state['finger'] = self.s_finger_adv.value
        self.state['frotate'] = self.s_frotate_adv.value

        self.s_finger_norm.value = self.state['finger']
        self.s_frotate_norm.value = self.state['frotate']

        self.update_visualizer()
        self.send_to_esp()

    def on_norm_slider_change(self, instance, value):
        self.state['finger'] = self.s_finger_norm.value
        self.state['frotate'] = self.s_frotate_norm.value

        self.s_finger_adv.value = self.state['finger']
        self.s_frotate_adv.value = self.state['frotate']

        self.send_to_esp()

    def update_visualizer(self):
        self.arm_vis.set_target(self.state['x'], self.state['y'], self.state['theta'])
        if self.arm_vis.is_reachable:
            self.lbl_status.text = "Status: IN REACH"
            self.lbl_status.color = (0, 1, 0.5, 1)
        else:
            self.lbl_status.text = "Status: OUT OF REACH"
            self.lbl_status.color = (1, 0.2, 0.2, 1)

    def update_loop(self, dt):
        changed = False

        # Joystick 1: End-Effector XY Controls
        if abs(self.joy1.vector_y) > 0.3:
            self.state['y'] += (10.0 if self.joy1.vector_y > 0 else -10.0)
            self.state['y'] = max(-150.0, min(450.0, self.state['y']))
            changed = True
        if abs(self.joy1.vector_x) > 0.3:
            self.state['x'] += (10.0 if self.joy1.vector_x > 0 else -10.0)
            self.state['x'] = max(-300.0, min(480.0, self.state['x']))
            changed = True

        # Joystick 2: Wrist Theta & Base Controls
        if abs(self.joy2.vector_y) > 0.3:
            self.state['theta'] += (5.0 if self.joy2.vector_y > 0 else -5.0)
            self.state['theta'] = max(-180.0, min(180.0, self.state['theta']))
            changed = True
        if abs(self.joy2.vector_x) > 0.3:
            self.state['base'] += (5.0 if self.joy2.vector_x > 0 else -5.0)
            self.state['base'] = max(0.0, min(180.0, self.state['base']))
            changed = True

        if changed:
            self.s_x.value = self.state['x']
            self.s_y.value = self.state['y']
            self.s_theta.value = self.state['theta']
            self.s_base.value = self.state['base']
            self.update_visualizer()
            self.send_to_esp()

    def send_to_esp(self):
        def _req():
            try:
                requests.get(ESP_URL, params=self.state, timeout=0.2)
            except Exception:
                pass
        Thread(target=_req).start()


if __name__ == '__main__':
    RobotApp().run()
