import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Image, PointCloud2, PointField
import time

from rclpy.qos import QoSProfile, ReliabilityPolicy, DurabilityPolicy

# Mirror include/sensor_sim_cpp/sensor_payload_profile.hpp (sensor_msgs path)
NUM_LIDARS = 3
NUM_CAMERAS = 6
POINTCLOUD_WIDTH = 131_072
IMAGE_WIDTH = 1920
IMAGE_HEIGHT = 548
LIDAR_TIMER_S = 0.033
CAMERA_TIMER_S = 0.1

qos = QoSProfile(
    depth=1,
    reliability=ReliabilityPolicy.BEST_EFFORT,
    durability=DurabilityPolicy.VOLATILE
)



class SensorSimNode(Node):
    def __init__(self):
        super().__init__('sensor_simulator')
        self.get_logger().info('Pre-allocating dummy messages to isolate RMW CPU load...')

        # Initialize lidars with staggered timers
        for i in range(NUM_LIDARS):
            pub = self.create_publisher(PointCloud2, f'/lidar_{i+1}/points', qos)
            msg = self.create_dummy_pointcloud(f'lidar_{i+1}_link')
            self.create_timer(LIDAR_TIMER_S, self.make_publish_callback(pub, msg))
            time.sleep(0.01)  # Stagger initialization to offset timer execution

        # Initialize cameras with staggered timers
        for i in range(NUM_CAMERAS):
            pub = self.create_publisher(Image, f'/camera_{i+1}/image_raw', qos)
            msg = self.create_dummy_image(f'camera_{i+1}_link')
            self.create_timer(CAMERA_TIMER_S, self.make_publish_callback(pub, msg))
            time.sleep(0.01)

        self.get_logger().info('Publishing asynchronously at 10 Hz...')

    def make_publish_callback(self, pub, msg):
        # Closure to bind the specific publisher and message to its own timer
        def callback():
            msg.header.stamp = self.get_clock().now().to_msg()
            pub.publish(msg)
        return callback

    def create_dummy_pointcloud(self, frame_id):
        msg = PointCloud2()
        msg.header.frame_id = frame_id
        msg.height = 1
        msg.width = POINTCLOUD_WIDTH
        msg.is_bigendian = False
        msg.is_dense = True
        msg.fields = [
            PointField(name='x', offset=0, datatype=PointField.FLOAT32, count=1),
            PointField(name='y', offset=4, datatype=PointField.FLOAT32, count=1),
            PointField(name='z', offset=8, datatype=PointField.FLOAT32, count=1),
            PointField(name='intensity', offset=12, datatype=PointField.FLOAT32, count=1),
        ]
        msg.point_step = 16
        msg.row_step = msg.point_step * msg.width
        msg.data = bytes(msg.row_step) 
        return msg

    def create_dummy_image(self, frame_id):
        msg = Image()
        msg.header.frame_id = frame_id
        msg.height = IMAGE_HEIGHT
        msg.width = IMAGE_WIDTH
        msg.encoding = 'rgb8'
        msg.step = msg.width * 3
        msg.data = bytes(msg.height * msg.step)
        return msg

def main(args=None):
    rclpy.init(args=args)
    node = SensorSimNode()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()

if __name__ == '__main__':
    main()