#include "rclcpp/rclcpp.hpp"
#include <geometry_msgs/msg/twist.hpp>
#include <std_msgs/msg/color_rgba.hpp>

#include "quanser/quanser_hid.h"

using namespace std::chrono_literals;

t_game_controller gamepad;
t_error result;

t_uint8 controller_number=1;
t_uint16 buffer_size=12;

t_double deadzone[6]={0};
t_double saturation[6]={0};

t_boolean auto_center=false;
t_uint16 max_force_feedback_effects=0;
t_double force_feedback_gain=0;

t_game_controller_states data;
t_boolean is_new;

class CommandPublisher : public rclcpp::Node
{

public:

CommandPublisher():Node("joystick")

{

cmd_pub=
create_publisher<geometry_msgs::msg::Twist>(
"cmd_vel",10);

led_pub=
create_publisher<std_msgs::msg::ColorRGBA>(
"/qbot_led_strip",10);


result=game_controller_open(
controller_number,
buffer_size,
deadzone,
saturation,
auto_center,
max_force_feedback_effects,
force_feedback_gain,
&gamepad);

timer=
create_wall_timer(
100ms,
std::bind(&CommandPublisher::loop,this));

}

private:

rclcpp::Publisher<
geometry_msgs::msg::Twist>::SharedPtr cmd_pub;

rclcpp::Publisher<
std_msgs::msg::ColorRGBA>::SharedPtr led_pub;

rclcpp::TimerBase::SharedPtr timer;


void setLED(float r,float g,float b)
{

std_msgs::msg::ColorRGBA c;

c.r=r;
c.g=g;
c.b=b;
c.a=1.0;

led_pub->publish(c);

}

void loop()
{

if(result<0)
return;

game_controller_poll(
gamepad,
&data,
&is_new);

double steering=-data.x;

bool LB=((data.buttons&(1<<4))/16);
bool RB=((data.buttons&(1<<5))/32);
bool A=(data.buttons&(1<<0));
bool X=((data.buttons&(1<<2))/4);

double throttle=0;

if(X==1)
{

geometry_msgs::msg::Twist stop;

cmd_pub->publish(stop);

setLED(1,0,0); // red kill

rclcpp::shutdown();

return;

}

if(LB==1)
{

if(data.rz!=0)
throttle=0.3*(0.5+0.5*data.rz);

if(A==1)
throttle=-throttle;

double steering_cmd=0.5*steering;

if(RB==1)
{

throttle*=0.5;
steering_cmd*=0.5;

}

geometry_msgs::msg::Twist twist;

twist.linear.x=throttle;
twist.angular.z=steering_cmd;

cmd_pub->publish(twist);


// LED COLORS

if(throttle>0)
setLED(0,1,0); // green forward

else if(throttle<0)
setLED(0,0,1); // blue reverse

else
setLED(1,1,0); // yellow stop

}
else
{

geometry_msgs::msg::Twist stop;

cmd_pub->publish(stop);

setLED(1,1,0);

}

}

};


int main(int argc,char** argv)
{

rclcpp::init(argc,argv);

rclcpp::spin(
std::make_shared<CommandPublisher>());

rclcpp::shutdown();

return 0;

}
