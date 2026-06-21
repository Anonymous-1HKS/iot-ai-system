from fastapi import FastAPI, Depends
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel
from sqlalchemy import create_engine, Column, Integer, Float, String, DateTime
from sqlalchemy.orm import declarative_base, sessionmaker, Session
from datetime import datetime

# 1. Cấu hình Database (SQLite)
SQLALCHEMY_DATABASE_URL = "sqlite:///./sensor_data.db"
engine = create_engine(SQLALCHEMY_DATABASE_URL, connect_args={"check_same_thread": False})
SessionLocal = sessionmaker(autocommit=False, autoflush=False, bind=engine)
Base = declarative_base()

# 2. Tạo bảng CSDL lưu lịch sử cảm biến
class SensorRecord(Base):
    __tablename__ = "sensors"
    id = Column(Integer, primary_key=True, index=True)
    timestamp = Column(DateTime, default=datetime.now)
    temperature = Column(Float)
    humidity = Column(Float)
    accel_x = Column(Float)
    rain_status = Column(String)

Base.metadata.create_all(bind=engine)

# 3. Khởi tạo ứng dụng FastAPI
app = FastAPI()

# Cho phép Website nội bộ truy cập API (CORS)
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# 4. Định nghĩa cấu trúc dữ liệu gửi lên từ ESP32
class SensorData(BaseModel):
    temperature: float
    humidity: float
    accel_x: float
    rain_status: str

# Hàm kết nối Database
def get_db():
    db = SessionLocal()
    try:
        yield db
    finally:
        db.close()

# --- API ENDPOINTS ---

# Nhận dữ liệu từ ESP32 và lưu vào CSDL
@app.post("/api/sensors")
def receive_sensor_data(data: SensorData, db: Session = Depends(get_db)):
    new_record = SensorRecord(
        temperature=data.temperature,
        humidity=data.humidity,
        accel_x=data.accel_x,
        rain_status=data.rain_status
    )
    db.add(new_record)
    db.commit()
    return {"message": "Đã lưu dữ liệu thành công!"}

# Gửi dữ liệu mới nhất cho Website hiển thị
@app.get("/api/sensors/latest")
def get_latest_data(db: Session = Depends(get_db)):
    record = db.query(SensorRecord).order_by(SensorRecord.timestamp.desc()).first()
    if not record:
        return {"error": "Chưa có dữ liệu"}
    return record