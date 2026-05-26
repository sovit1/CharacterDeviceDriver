#include<linux/module.h>
#include<linux/fs.h>
#include<linux/cdev.h>
#include<linux/device.h>
#include<linux/uaccess.h>


#define DEV_MEM_SIZE 512

char device_buffer[DEV_MEM_SIZE];

/*This holds the device no*/
dev_t device_number;
 
/*Cdev variable*/
struct cdev pcd_cdev;

loff_t pcd_lseek(struct file* filp , loff_t off, int whence)
{
	loff_t temp;
	pr_info("llseek requested \n");
	pr_info("Current value of the file position =%lld\n", filp->f_pos);
	switch(whence)
	{
		
		case SEEK_SET:
			if((off > DEV_MEM_SIZE ) || (off <0))
			filp->f_pos = off;
			break;
		case SEEK_CUR:
			temp = filp->f_pos +off;
			if((temp  > DEV_MEM_SIZE ) || (temp <0))
				return -EINVAL;
		         filp->f_pos += off;
		         break;
		case SEEK_END:
			 temp = DEV_MEM_SIZE + off;
			 if((temp > DEV_MEM_SIZE ) || (temp <0))
				 return -EINVAL;
		          filp->f_pos = DEV_MEM_SIZE + off;
		          break;
		default:
		       return -EINVAL;	  
}

ssize_t pcd_read(struct file* filp, char __user *buff, size_t count, loff_t* f_pos)
{
	pr_info("Read requested for %zu bytes \n", count);
        pr_info("Current file position = %lld\n",*f_pos);
       	/*Adjust the count*/
	if(*f_pos +count > DEV_MEM_SIZE)
		count = DEV_MEM_SIZE - *f_pos ;

	/*copy to user*/
	if(copy_to_user(buff ,&device_buffer[*f_pos], count)){
		return -EFAULT;
	}
	/*Update the current file pos*/
	*f_pos += count;
        
        pr_info("Number of bytes successfully read = %zu\n", count);
	pr_info("Updated file position = %lld \n", *f_pos);

        /* Return no. of bytes which have been successfully read*/
	return count;
}


ssize_t pcd_write(struct file* filp, const char __user *buff, size_t count, loff_t* f_pos)
{
	pr_info("Write requested for %zu bytes\n", count);
         
	
        pr_info("Current file position = %lld\n",*f_pos);
        /*Adjust the count*/
        if(*f_pos +count > DEV_MEM_SIZE)
                count = DEV_MEM_SIZE - *f_pos ;
        if(!count)
	       return -ENOMEM;	



        /*copy to user*/
        if(copy_from_user(&device_buffer[*f_pos],buff,  count)){
                return -EFAULT;
        }
        /*Update the current file pos*/
        *f_pos += count;

        pr_info("Number of bytes successfully WRITTEN = %zu\n", count);
        pr_info("Updated file position = %lld \n", *f_pos);

        /* Return no. of bytes which have been successfully written*/
        return count;

}


int pcd_open(struct inode* inode, struct file* filp)
{	
	pr_info("Open was successful\n");
	return 0;
}



int pcd_release(struct inode* inode, struct file* filp)
{
	pr_info("Close was successful\n");
	return 0;
}



/*file operations of the driver*/
struct file_operations pcd_fops;
struct class* class_pcd;

struct device* device_pcd;
/*Module initialization function*/
static int __init pcd_driver_init(void)
{

      /* 1. Dynamically allocate a device no.*/
      alloc_chrdev_region(&device_number, 0 ,1, "PCD");

      pr_info("%s : Device number <major>:<minor>= %d:%d\n",__func__, MAJOR(device_number), MINOR(device_number));
      /*2.  Initiialization  of cdev structure */
   
      cdev_init(&pcd_cdev , &pcd_fops);
     
       /*3 Register a device (cdev structure ) with VFS*/
      pcd_cdev.owner = THIS_MODULE; //Module cannot be removed when struct in use
      cdev_add(&pcd_cdev, device_number, 1); //1 is no. minor devices//
/* create a device class under /sys/class*/
class_pcd =  class_create( "pcd_class");

       /*populate the sysfs with device information*/
      device_pcd =  device_create(class_pcd, NULL, device_number, NULL, "pcd");
      pr_info("Module init was successful\n");       
	return 0;
}

/*Module cleanup function*/
static void __exit pcd_driver_cleanup(void)
{
//The last thing we did in init should be first here. reverse chronological order
 device_destroy(class_pcd, device_number);
 class_destroy(class_pcd);
 cdev_del(&pcd_cdev);
 unregister_chrdev_region(device_number , 1);
 pr_info("Module unloaded\n");


}


module_init(pcd_driver_init);
module_exit(pcd_driver_cleanup);


MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sovit");
MODULE_DESCRIPTION("Pseudo character device driver \n");



