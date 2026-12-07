/*M!999999\- enable the sandbox mode */ 
-- MariaDB dump 10.20-13.0.2-MariaDB, for Win64 (AMD64)
--
-- Host: 127.0.0.1    Database: rcs_vesa_db
-- ------------------------------------------------------
-- Server version	13.0.2-MariaDB

/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!40101 SET NAMES utf8mb4 */;
/*!40103 SET @OLD_TIME_ZONE=@@TIME_ZONE */;
/*!40103 SET TIME_ZONE='+00:00' */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*M!100616 SET @OLD_NOTE_VERBOSITY=@@NOTE_VERBOSITY, NOTE_VERBOSITY=0 */;

--
-- Table structure for table `lamp_configs`
--

DROP TABLE IF EXISTS `lamp_configs`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8mb4 */;
CREATE TABLE `lamp_configs` (
  `lamp_no` int(11) NOT NULL,
  `board_name` varchar(50) NOT NULL,
  `ip_address` varchar(50) DEFAULT NULL,
  `mac_address` varchar(17) DEFAULT NULL,
  `channel` int(11) NOT NULL,
  `poi_id` int(11) DEFAULT NULL,
  `is_enabled` tinyint(1) NOT NULL,
  `updated_at` datetime NOT NULL DEFAULT current_timestamp(),
  PRIMARY KEY (`lamp_no`),
  KEY `poi_id` (`poi_id`),
  CONSTRAINT `1` FOREIGN KEY (`poi_id`) REFERENCES `map_pois` (`id`) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `lamp_configs`
--

SET @OLD_AUTOCOMMIT=@@AUTOCOMMIT, @@AUTOCOMMIT=0;
LOCK TABLES `lamp_configs` WRITE;
/*!40000 ALTER TABLE `lamp_configs` DISABLE KEYS */;
INSERT INTO `lamp_configs` VALUES
(1,'vesa-lamp1','192.168.30.177','20:9B:A9:8C:72:D8',2,NULL,1,'2026-11-02 15:48:44'),
(2,'vesa-lamp2','192.168.30.178','7C:D5:44:32:A8:74',2,NULL,1,'2026-11-02 15:34:11'),
(3,'vesa-lamp3','192.168.30.179','7C:D5:44:32:AA:D4',2,NULL,1,'2026-11-02 15:57:00'),
(4,'vesa-lamp4','192.168.30.180','7C:D5:44:32:B1:1C',0,NULL,1,'2026-11-02 16:24:37'),
(5,'vesa-lamp5','192.168.30.181','70:4B:CA:18:11:34',2,NULL,1,'2026-11-02 16:40:38'),
(6,'vesa-lamp6','192.168.30.188','48:AF:F3:67:34:F0',2,NULL,1,'2026-11-02 14:52:01'),
(7,'vesa-lamp7','192.168.30.183','7C:D5:44:32:A7:F0',2,NULL,1,'2026-11-02 17:59:05'),
(8,'vesa-lamp8','192.168.30.189','48:AF:F3:67:35:68',2,NULL,1,'2026-11-06 17:22:52'),
(9,'vesa-lamp9','192.168.30.185','48:AF:F3:67:34:C8',2,NULL,1,'2026-11-06 17:24:53'),
(10,'vesa-lamp10','192.168.30.186','70:4B:CA:18:12:50',2,NULL,1,'2026-11-06 17:17:34'),
(11,'vesa-lamp11','192.168.30.187','70:4B:CA:18:11:14',2,NULL,1,'2026-11-06 17:21:54');
/*!40000 ALTER TABLE `lamp_configs` ENABLE KEYS */;
UNLOCK TABLES;
COMMIT;
SET AUTOCOMMIT=@OLD_AUTOCOMMIT;
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*M!100616 SET NOTE_VERBOSITY=@OLD_NOTE_VERBOSITY */;

-- Dump completed on 2026-11-25 10:18:50
